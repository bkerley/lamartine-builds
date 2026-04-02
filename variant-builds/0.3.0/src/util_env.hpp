#pragma once

#include <string>

namespace util_env {
std::string getenv(const char* name, const char* default_value);
}
