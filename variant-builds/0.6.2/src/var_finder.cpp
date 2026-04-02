#include "var_finder.hpp"

#include <limits.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <vector>

std::string var_finder::find_var_path() {
  if (const char* env = std::getenv("LAMARTINE_VAR_PATH")) {
    return std::string{env};
  }

  std::vector<std::string> possible_paths = {
      "/var/lib/lamartine", // system-wide
      "./var"               // dev
  };

  for (const auto& path : possible_paths) {
    if (std::filesystem::exists(path) && std::filesystem::is_directory(path)) {
      return path;
    }
  }

  // Default fallback
  return "/tmp/lamartine_var";
}