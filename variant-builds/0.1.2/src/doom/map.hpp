#pragma once

#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <ostream>
#include <string>
#include <unordered_set>
#include <vector>

namespace doom {
class MapClass {};

class Vertex;
class Linedef;
class Sidedef;
class Sector;
class Polygon;
class Map;
} // namespace doom

namespace std {
template <> struct hash<doom::Linedef> {
  std::size_t operator()(const doom::Linedef& linedef) const;
};

template <> struct hash<doom::Vertex> {
  std::size_t operator()(const doom::Vertex& vertex) const;
};
} // namespace std

namespace doom {
class Vertex : public MapClass {
public:
  double x, y;

  bool operator==(const Vertex& other) const;
  bool operator!=(const Vertex& other) const;
};

class Polygon : public std::vector<Vertex> {};

class Sector : public MapClass {
public:
  std::size_t index;

  std::string texturefloor;
  std::string textureceiling;

  int32_t heightceiling, heightfloor;

  std::multimap<std::size_t, std::size_t> linedef_indices_by_vertex_id;

  std::vector<Polygon> get_polygons(const Map& map);

private:
  std::vector<Polygon> polygons;
};

class Sidedef : public MapClass {
public:
  std::size_t index;
  int32_t si;
  std::optional<Sector> sector;

  void materialize(const Map& map);
};

class Linedef : public MapClass {
public:
  size_t index;

  int32_t v1i, v2i;
  std::optional<Vertex> v1, v2;

  int32_t fsi;
  std::optional<int32_t> bsi;

  std::optional<Sidedef> fs, bs;

  bool secret = false;

  bool operator==(const Linedef& other) const;

  enum class DrawStyle {
    no_draw,
    one_sided,
    different_ceilings,
    different_floors,
    secret
  };

  DrawStyle draw_style();

  void materialize(Map& map);
};

class Map {
public:
  std::vector<Vertex> vertices;
  std::vector<Linedef> linedefs;
  std::vector<Sidedef> sidedefs;
  std::vector<Sector> sectors;

  void index_vertexes();
  void index_linedefs();
  void index_sidedefs();
  void index_sectors();

  double min_x = std::numeric_limits<double>::max();
  double max_x = std::numeric_limits<double>::min();
  double min_y = std::numeric_limits<double>::max();
  double max_y = std::numeric_limits<double>::min();

  std::multimap<std::string, size_t> sector_indexes_by_texturefloor = {};
  std::multimap<std::string, size_t> sector_indexes_by_textureceiling = {};
  std::multimap<Linedef::DrawStyle, size_t> linedef_indexes_by_drawstyle = {};
};
}; // namespace doom

// support

// ostream operator<<

std::ostream& operator<<(std::ostream& os, const doom::Vertex& v);
std::ostream& operator<<(std::ostream& os, const doom::Linedef& l);
std::ostream& operator<<(std::ostream& os, const doom::Sector& s);
std::ostream& operator<<(std::ostream& os, const doom::Sidedef& sd);
std::ostream& operator<<(std::ostream& os, const doom::Map& m);
std::ostream& operator<<(std::ostream& os, const doom::Polygon& p);
