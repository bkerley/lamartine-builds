#include "share_finder.hpp"

#include <limits.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <vector>

std::string get_executable_path() {
  char result[PATH_MAX];
  ssize_t count = readlink("/proc/self/exe", result, PATH_MAX);
  if (count != -1) {
    result[count] = '\0';
    return std::string(result);
  }
  return "";
}

std::string share_finder::find_share_path() {
  if (const char* env = std::getenv("LAMARTINE_SHARE_PATH")) {
    return std::string{env};
  }

  // Get the executable directory
  std::string exe_path = get_executable_path();
  if (!exe_path.empty()) {
    std::filesystem::path bin_path(exe_path);
    std::filesystem::path exe_dir = bin_path.parent_path();

    // Common installation layout: share directory in ../share/lamartine/
    // relative to binary
    std::filesystem::path share_path =
        exe_dir.parent_path() / "share" / "lamartine";
    if (std::filesystem::exists(share_path / "views" / "index.html.mustache")) {
      return share_path.string() + "/";
    }
  }

  // Check standard installation locations
  std::vector<std::string> possible_paths = {
      "./share/",                    // Local development path
      "/usr/local/share/lamartine/", // Standard local installation
      "/usr/share/lamartine/"        // System-wide installation
  };

  for (const auto& path : possible_paths) {
    // Check if the views directory and a template file exists
    if (std::filesystem::exists(path + "views/index.html.mustache")) {
      return path;
    }
  }

  // Default fallback
  return "./share/";
}

std::string share_finder::find_views_path() {
  std::string share_path = find_share_path();
  return share_path + "views/";
}

std::string share_finder::find_static_path() {
  std::string share_path = find_share_path();
  return share_path + "static/";
}

std::string share_finder::find_flats_path() {
  std::string share_path = find_share_path();
  return share_path + "flats/";
}
