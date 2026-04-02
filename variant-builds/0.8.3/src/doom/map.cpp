#include "map.hpp"

#include <crow/logging.h>

#include <algorithm>

using namespace doom;

std::vector<Polygon> Sector::get_polygons(const Map& map) {
  if (!polygons.empty()) { return polygons; }

  std::vector<Polygon> maybe_polygons;
  std::unordered_set<size_t> unmatched_linedef_indices;
  for (const auto& [_vertex_id, linedef_index] : linedef_indices_by_vertex_id) {
    unmatched_linedef_indices.insert(linedef_index);
  }

  while (!unmatched_linedef_indices.empty()) {
    Polygon current_polygon = {};

    // Start with any line
    std::size_t current_linedef_index = *(unmatched_linedef_indices.begin());
    const Linedef& current_line = map.linedefs.at(current_linedef_index);
    unmatched_linedef_indices.erase(current_linedef_index);

    std::size_t start_vertex_id = current_line.v1i;
    std::size_t current_vertex_id = current_line.v2i;
    Vertex start_vertex = map.vertices.at(current_line.v1i);
    Vertex current_vertex = map.vertices.at(current_line.v2i);
    current_polygon.push_back(start_vertex);
    current_polygon.push_back(current_vertex);

    // Continue tracing until we can't find more lines or return to start
    bool completed_polygon = false;
    while (!unmatched_linedef_indices.empty() && !completed_polygon) {
      // Look for a line that starts or ends at current_vertex
      auto potential_linedef_indices =
          linedef_indices_by_vertex_id.equal_range(current_vertex_id);
      if (potential_linedef_indices.first == potential_linedef_indices.second) {
        break;
      }

      // Find a linedef that isn't the current one AND is still unmatched
      std::size_t actual_linedef_index = 0;
      bool found_valid_linedef = false;

      for (auto it = potential_linedef_indices.first;
           it != potential_linedef_indices.second; ++it) {
        if (it->second != current_linedef_index &&
            unmatched_linedef_indices.count(it->second) > 0) {
          actual_linedef_index = it->second;
          found_valid_linedef = true;
          break;
        }
      }

      if (!found_valid_linedef) { break; }

      const Linedef& actual_linedef = map.linedefs.at(actual_linedef_index);

      // Determine which vertex to add next
      Vertex next_vertex;
      if (map.vertices.at(actual_linedef.v1i) == current_vertex) {
        current_vertex_id = actual_linedef.v2i;
        next_vertex = map.vertices.at(actual_linedef.v2i);
      } else {
        current_vertex_id = actual_linedef.v1i;
        next_vertex = map.vertices.at(actual_linedef.v1i);
      }

      // Remove the linedef from unmatched set immediately
      unmatched_linedef_indices.erase(actual_linedef_index);

      // Check if we've completed a loop back to start
      if (next_vertex == start_vertex) {
        // Completed polygon - don't add the start vertex again
        completed_polygon = true;
        break;
      }

      // Add the next vertex and continue
      current_polygon.push_back(next_vertex);
      current_vertex = next_vertex;
      current_linedef_index = actual_linedef_index;
    }

    // Only keep polygons with at least 3 vertices
    if (current_polygon.size() >= 3) {
      maybe_polygons.push_back(current_polygon);
    }
  }

  // Store valid polygons
  for (const auto& polygon : maybe_polygons) {
    if (polygon.size() >= 3) {
      polygons.push_back(polygon);
      if (polygon.front() == polygon.back()) { polygons.back().pop_back(); }
    }
  }

  if (polygons.empty()) {
    CROW_LOG_ERROR << "Sector " << this->index << " has no valid polygons";
    // just eat it, freedoom e3m6 sector 110
    return polygons = {};
  }

  return polygons;
}

void Sidedef::materialize(const Map& map) {
  if (sector.has_value()) {
    return; // Already materialized
  }

  sector = map.sectors.at(si);
}

void Linedef::materialize(Map& map) {
  if (fs.has_value()) {
    return; // Already materialized
  }

  v1 = map.vertices.at(v1i);
  v2 = map.vertices.at(v2i);

  fs = map.sidedefs.at(fsi);
  map.sectors.at(fs->si).linedef_indices_by_vertex_id.insert({v1i, index});
  map.sectors.at(fs->si).linedef_indices_by_vertex_id.insert({v2i, index});

  if (bsi.has_value()) {
    bs = map.sidedefs.at(bsi.value());
    map.sectors.at(bs->si).linedef_indices_by_vertex_id.insert({v1i, index});
    map.sectors.at(bs->si).linedef_indices_by_vertex_id.insert({v2i, index});
  }
}

Linedef::DrawStyle Linedef::draw_style() {
  if (secret) { return DrawStyle::secret; }

  if (!bs.has_value()) { return DrawStyle::one_sided; }

  if (fs->sector->heightfloor != bs->sector->heightfloor) {
    return DrawStyle::different_floors;
  }

  if (fs->sector->heightceiling != bs->sector->heightceiling) {
    return DrawStyle::different_ceilings;
  }

  return DrawStyle::no_draw;
}

bool Vertex::operator==(const Vertex& other) const {
  return x == other.x && y == other.y;
}

bool Vertex::operator!=(const Vertex& other) const {
  if (x != other.x) return true;
  if (y != other.y) return true;
  return false;
}

bool Linedef::operator==(const Linedef& other) const {
  if (v1i != other.v1i) return false;
  if (v2i != other.v2i) return false;
  if (fsi != other.fsi) return false;
  if (bsi.has_value() != other.bsi.has_value()) return false;
  if (bsi.has_value() && bsi.value() != other.bsi.value()) return false;
  if (secret != other.secret) return false;

  return true;
}

void Map::index_vertexes() {
  if (vertices.empty()) return;
  if (min_x != std::numeric_limits<double>::max()) return;

  for (const auto& vertex : vertices) {
    if (vertex.x < min_x) min_x = vertex.x;
    if (vertex.x > max_x) max_x = vertex.x;
    if (vertex.y < min_y) min_y = vertex.y;
    if (vertex.y > max_y) max_y = vertex.y;
  }
}

void Map::index_linedefs() {
  if (linedefs.empty()) return;
  if ((linedefs.size() > 1) && (linedefs.at(1).index == 1)) return;

  for (size_t i = 0; i < linedefs.size(); ++i) {
    linedefs[i].index = i;
    linedef_indexes_by_drawstyle.insert({linedefs[i].draw_style(), i});
  }
}
void Map::index_sidedefs() {
  if (sidedefs.empty()) return;
  if ((sidedefs.size() > 1) && (sidedefs.at(1).index == 1)) return;

  for (size_t i = 0; i < sidedefs.size(); ++i) {
    sidedefs[i].index = i;
  }
}

void Map::index_sectors() {
  if (sectors.empty()) return;
  if ((sectors.size() > 1) && (sectors.at(1).index == 1)) return;

  for (size_t i = 0; i < sectors.size(); ++i) {
    sectors[i].index = i;
    sector_indexes_by_texturefloor.insert({sectors[i].texturefloor, i});
    sector_indexes_by_textureceiling.insert({sectors[i].textureceiling, i});
  }
}

std::size_t std::hash<Linedef>::operator()(const Linedef& linedef) const {
  std::size_t h1 = std::hash<int32_t>{}(linedef.v1i);
  std::size_t h2 = std::hash<int32_t>{}(linedef.v2i);
  std::size_t h3 = std::hash<int32_t>{}(linedef.fsi);
  std::size_t h4 =
      linedef.bsi.has_value() ? std::hash<int32_t>{}(linedef.bsi.value()) : 0;
  std::size_t h5 = std::hash<bool>{}(linedef.secret);

  return h1 ^ (h2 << 1) ^ (h3 << 2) ^ (h4 << 3) ^ (h5 << 4);
}

std::size_t std::hash<Vertex>::operator()(const Vertex& vertex) const {
  std::size_t h1 = std::hash<double>{}(vertex.x);
  std::size_t h2 = std::hash<double>{}(vertex.y);
  return h1 ^ (h2 << 1);
}

// ostream operator<<

std::ostream& operator<<(std::ostream& os, const doom::Vertex& v) {
  os << "Vertex(" << v.x << ", " << v.y << ")";
  return os;
}
std::ostream& operator<<(std::ostream& os, const doom::Linedef& l) {
  os << "Linedef(";
  if (l.v1.has_value()) {
    os << "v1: " << *(l.v1);
  } else {
    os << "v1i: " << l.v1i;
  }
  if (l.v2.has_value()) {
    os << ", v2: " << *(l.v2);
  } else {
    os << ", v2i: " << l.v2i;
  }
  os << ", fsi: " << l.fsi << ", bsi: "
     << (l.bsi.has_value() ? std::to_string(l.bsi.value()) : "none")
     << ", secret: " << (l.secret ? "true" : "false") << ")";
  return os;
}
std::ostream& operator<<(std::ostream& os, const doom::Sector& s) {
  os << "Sector(" << "index: " << s.index
     << ", texturefloor: " << s.texturefloor
     << ", textureceiling: " << s.textureceiling
     << ", heightceiling: " << s.heightceiling
     << ", heightfloor: " << s.heightfloor << ")";
  return os;
}
std::ostream& operator<<(std::ostream& os, const doom::Sidedef& sd) {
  os << "Sidedef(si: " << sd.si
     << ", sector: " << (sd.sector.has_value() ? "present" : "none") << ")";
  return os;
}
std::ostream& operator<<(std::ostream& os, const doom::Map& m) {
  os << "Map(vertices: " << m.vertices.size()
     << ", linedefs: " << m.linedefs.size()
     << ", sidedefs: " << m.sidedefs.size() << ", sectors: " << m.sectors.size()
     << ")";
  return os;
}
std::ostream& operator<<(std::ostream& os, const doom::Polygon& p) {
  os << "Polygon(size: " << p.size() << ", vertices: [";
  for (const auto& vertex : p) {
    os << vertex << ", ";
  }
  os << "])";
  return os;
}
