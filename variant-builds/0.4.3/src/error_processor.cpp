#include "error_processor.hpp"

#include <crow/logging.h>

#include <filesystem>
#include <stdexcept>

#include "share_finder.hpp"
#include "watcher.hpp"

namespace error_processor {

void write_error_svg(const std::filesystem::path& enqueued_path) {
  try {
    // Find the share path and construct path to lamartine-failed.svg
    std::string share_path = share_finder::find_share_path();
    std::filesystem::path error_svg_source =
        std::filesystem::path(share_path) / "lamartine-failed.svg";

    // Check if the source error SVG exists
    if (!std::filesystem::exists(error_svg_source)) {
      throw std::runtime_error("Error SVG not found at: " +
                               error_svg_source.string());
    }

    // Construct the destination path in the completed directory
    // Replace the extension with .svg and use the original filename
    std::filesystem::path destination_filename =
        enqueued_path.filename().replace_extension(".svg");
    std::filesystem::path destination_path =
        Watcher::get_completed_file_path(destination_filename.string());

    // Copy the error SVG to the destination
    std::filesystem::copy_file(
        error_svg_source, destination_path,
        std::filesystem::copy_options::overwrite_existing);

    CROW_LOG_INFO << "Copied error SVG from " << error_svg_source.string()
                  << " to " << destination_path.string();

  } catch (const std::exception& e) {
    CROW_LOG_ERROR << "Failed to write error SVG for " << enqueued_path.string()
                   << ": " << e.what();
    throw;
  }
}

} // namespace error_processor
