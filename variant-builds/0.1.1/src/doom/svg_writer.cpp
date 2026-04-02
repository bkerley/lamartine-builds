#include "svg_writer.hpp"

#include <libxml/xmlerror.h>
#include <libxml/xmlwriter.h>

#include <fstream>
#include <functional>

#include "../base64.hpp"
#include "../share_finder.hpp"

using namespace doom;

#define gtz(x) expect_gteq_zero([this]() { return x; })

class doom::SvgWriterImpl {
public:
  SvgWriterImpl(doom::Map& m, const std::string& filename) : map(m) {
    writer = xmlNewTextWriterFilename(filename.c_str(), 0);
    xmlTextWriterSetIndent(writer, 2);
  }

  ~SvgWriterImpl() {
    if (writer) {
      xmlFreeTextWriter(writer);
      writer = nullptr;
    }
  }

  void write() {
    gtz(xmlTextWriterStartDocument(writer, nullptr, "UTF-8", nullptr));
    write_preamble();
    write_patterns();
    write_background();
    write_sectors();
    write_linedefs();
    write_postamble();

    expect_gteq_zero([this]() { return xmlTextWriterEndDocument(writer); });
  }

private:
  doom::Map& map;
  xmlTextWriter* writer;

  void write_preamble() {
    gtz(xmlTextWriterStartElement(writer, BAD_CAST "svg"));
    attr("xmlns", "http://www.w3.org/2000/svg");
    attr("fill", "black");
    attr("transform", "scale(1, -1)");
    std::string viewbox = std::to_string(map.min_x - 1) + " " +
                          std::to_string(map.min_y - 1) + " " +
                          std::to_string(2 + map.max_x - map.min_x) + " " +
                          std::to_string(2 + map.max_y - map.min_y);
    attr("viewBox", viewbox);
  }

  const std::string data_uri_preamble = "data:image/png;base64,";
  void flat_to_data_uri(const std::string& flat_path, std::string& data_url) {
    std::ifstream flat(flat_path, std::ios::binary);
    if (!flat.is_open()) {
      throw std::runtime_error("Could not open flat texture: " + flat_path);
    }
    flat.seekg(0, std::ios::end);
    std::streampos flat_len = flat.tellg();
    flat.seekg(0, std::ios::beg);

    data_url.clear();
    data_url += data_uri_preamble;

    std::string data(flat_len, 0);
    if (!flat.read(data.data(), flat_len)) {
      throw std::runtime_error("Could not read flat texture: " + flat_path);
    }

    base64::encode_into(data, data_url, data_uri_preamble.size(),
                        base64::data_url_variant);
  }

  std::string lowercase(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return result;
  }

  void write_patterns() {
    std::string flats_path = share_finder::find_flats_path();
    std::string href;
    std::string prev = "_z";
    if (map.sector_indexes_by_texturefloor.begin()->first == prev) {
      prev = "_zz";
    }
    for (const auto& [texture, _] : map.sector_indexes_by_texturefloor) {
      if (texture == prev) {
        continue; // Skip duplicates
      }
      prev = texture;
      std::string this_flat_path = flats_path + lowercase(texture);
      gtz(xmlTextWriterStartElement(writer, BAD_CAST "pattern"));
      attr("id", texture);
      attr("viewBox", "0,0,64,64");
      attr("width", "64px");
      attr("height", "64px");
      attr("patternUnits", "userSpaceOnUse");
      gtz(xmlTextWriterStartElement(writer, BAD_CAST "image"));
      attr("width", "64");
      attr("height", "64");
      attr("x", "0");
      attr("y", "0");
      flat_to_data_uri(this_flat_path, href);
      attr("href", href);
      gtz(xmlTextWriterEndElement(writer)); // image
      gtz(xmlTextWriterEndElement(writer)); // pattern
    }
  }

  void write_background() {
    gtz(xmlTextWriterStartElement(writer, BAD_CAST "rect"));
    attr("x", std::to_string(map.min_x - 1).c_str());
    attr("y", std::to_string(map.min_y - 1).c_str());
    attr("width", std::to_string(2 + map.max_x - map.min_x).c_str());
    attr("height", std::to_string(2 + map.max_y - map.min_y).c_str());
    attr("fill", "black");
    gtz(xmlTextWriterEndElement(writer)); // rect
  }

  void write_sectors() {
    using namespace std::string_literals;
    for (const auto& [texture, sector_index] :
         map.sector_indexes_by_texturefloor) {
      doom::Sector& sector = map.sectors.at(sector_index);
      auto polygons = sector.get_polygons(map);
      std::string path;
      for (const auto& polygon : polygons) {
        path.append("M "s + std::to_string(polygon.front().x) + "," +
                    std::to_string(polygon.front().y));
        for (std::size_t i = 1; i < polygon.size(); ++i) {
          path.append(" L "s + std::to_string(polygon[i].x) + "," +
                      std::to_string(polygon[i].y));
        }
        path.append(" Z"); // Close the path
      }
      gtz(xmlTextWriterStartElement(writer, BAD_CAST "path"));
      attr("d", path);
      attr("fill", "url(#"s + texture + ")");
      attr("fill-rule", "evenodd");
      gtz(xmlTextWriterEndElement(writer)); // path
    }
  }

  std::string color_for_drawstyle(doom::Linedef::DrawStyle draw_style) {
    switch (draw_style) {
      case doom::Linedef::DrawStyle::no_draw:
        return "#000";
      case doom::Linedef::DrawStyle::one_sided:
        return "#f00";
      case doom::Linedef::DrawStyle::different_ceilings:
        return "#ff0";
      case doom::Linedef::DrawStyle::different_floors:
        return "#940";
      case doom::Linedef::DrawStyle::secret:
        return "#ff0";
    }

    throw std::runtime_error("Unknown draw style");
  }

  void flush_path(std::string& path, doom::Linedef::DrawStyle& style) {
    if (!path.empty()) {
      gtz(xmlTextWriterStartElement(writer, BAD_CAST "path"));
      attr("d", path);
      attr("stroke", color_for_drawstyle(style));
      attr("fill", "none");
      gtz(xmlTextWriterEndElement(writer)); // path
      path.clear();
    }
  }

  void write_linedefs() {
    using namespace std::string_literals;
    using DrawStyle = doom::Linedef::DrawStyle;
    DrawStyle prev = DrawStyle::no_draw;
    if (map.linedefs[0].draw_style() == DrawStyle::no_draw) {
      // always want the first one to start a new element
      prev = DrawStyle::secret;
    }

    std::string path;

    for (const auto& [draw_style, linedef_index] :
         map.linedef_indexes_by_drawstyle) {
      if (draw_style != prev) {
        flush_path(path, prev);
        prev = draw_style;
      }
      const doom::Linedef& linedef = map.linedefs.at(linedef_index);
      const doom::Vertex& v1 = map.vertices.at(linedef.v1i);
      const doom::Vertex& v2 = map.vertices.at(linedef.v2i);
      path.append("M"s + std::to_string(v1.x) + "," + std::to_string(v1.y) +
                  "L"s + std::to_string(v2.x) + "," + std::to_string(v2.y));
    }

    flush_path(path, prev);
  }

  void write_postamble() { gtz(xmlTextWriterEndElement(writer)); }
  // utils
  void attr(const std::string& name, const std::string& value) {
    expect_gteq_zero([this, name, value]() {
      return xmlTextWriterWriteAttribute(writer, BAD_CAST name.c_str(),
                                         BAD_CAST value.c_str());
    });
  }
  void attr(const char* name, const char* value) {
    expect_gteq_zero([this, name, value]() {
      return xmlTextWriterWriteAttribute(writer, BAD_CAST name, BAD_CAST value);
    });
  }

  void expect_gteq_zero(std::function<int()> f) {
    int result = f();
    if (result < 0) {
      throw std::runtime_error("XML writer error: " + std::to_string(result));
    }
  }
  void expect_xml_err_ok(std::function<int()> f) {
    int result = f();
    if (result != XML_ERR_OK) {
      throw std::runtime_error("XML writer error: " + std::to_string(result));
    }
  }
};

SvgWriter::SvgWriter(doom::Map& map, const std::string& filename)
    : impl(std::make_unique<SvgWriterImpl>(map, filename)) {}

SvgWriter::~SvgWriter() = default;

void SvgWriter::write() { impl->write(); }
