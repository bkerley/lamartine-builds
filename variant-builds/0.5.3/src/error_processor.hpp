#pragma once

#include <filesystem>

namespace error_processor {
void write_error_svg(const std::filesystem::path& enqueued_path);
}
