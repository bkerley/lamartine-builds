#include "map.hpp"

#include <crow/logging.h>

#include <filesystem>
#include <istream>

#include "../watcher.hpp"

using namespace tpl;

void Map::header() {
  std::filesystem::path found_map =
      Watcher::get_completed_file_path(map_name).replace_extension("svg");

  CROW_LOG_INFO << found_map << " exists? "
                << std::to_string(std::filesystem::exists(found_map));

  if (!std::filesystem::exists(found_map)) {
    error_response(404, "couldn't find map");
    already_sent_response = true;
    return;
  }

  std::ifstream maybe_map = {found_map};

  if (!maybe_map.good()) {
    error_response(500, "couldn't open map for reading");
    already_sent_response = true;
    return;
  }

  maybe_map.seekg(0, std::ios_base::end);

  std::string map_contents;
  std::streampos svg_size = maybe_map.tellg();

  map_contents.resize(svg_size);
  maybe_map.seekg(0);
  maybe_map.read(map_contents.data(), map_contents.size());

  maybe_map.close();

  tpl_context["map_contents"] = map_contents;
  tpl_context["map_name"] = map_name;
  tpl_context["svg_size"] = svg_size;
}

void Map::render() {
  if (already_sent_response) return;

  content_type("text/html");

  auto t = crow::mustache::load("map.html.mustache");
  res->write(t.render(tpl_context).dump());
  res->end();
}

void Map::set_map_name(const std::string& map_name_) { map_name = map_name_; }
