#include "upload.hpp"

#include <filesystem>

#include "../util_rand.hpp"
#include "../watcher.hpp"

using namespace tpl;
using namespace std::string_literals;

void Upload::header() {
  crow::multipart::message_view mv(req);
  auto params = mv.part_map;

  auto maybe_token = params.find("csrf_token");
  if (maybe_token == params.end()) {
    return error_response(400, "Missing CSRF token");
  }
  if (!check_csrf_token(std::string{maybe_token->second.body})) {
    return error_response(403, "Invalid CSRF token");
  }

  auto maybe_wad = params.find("wad");
  if (maybe_wad == params.end()) {
    return error_response(400, "Missing wad file");
  }

  auto& wad_part = maybe_wad->second;
  response_body.push_back("got " + std::to_string(wad_part.body.size()) +
                          " bytes in wad file\n");

  // send the wad part to watcher's incoming path
  std::filesystem::path temp_path =
      std::filesystem::temp_directory_path() /
      ("lamartine-upload-" + util_rand::rand_long_word() + ".wad");
  std::ofstream temp_file(temp_path, std::ios::binary);
  if (!temp_file) {
    return error_response(500, "Failed to create temporary file");
  }

  temp_file.write(wad_part.body.data(), wad_part.body.size());
  temp_file.close();

  std::filesystem::path queue_start_path = Watcher::get_incoming_file_path();

  std::filesystem::rename(temp_path, queue_start_path);

  response_body.push_back("Wad file saved to " + temp_path.string() + "\n");

  // 303 See Other
  // https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/Redirections
  res->code = 303;
  res->set_header(
      "Location",
      "/map/" + queue_start_path.filename().replace_extension("").string());
}

void Upload::render() {
  if (response_body.empty()) {
    res->write("No files uploaded.\n");
  } else {
    for (const auto& line : response_body) {
      res->write(line);
    }
  }

  res->end();
};
