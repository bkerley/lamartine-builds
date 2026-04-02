#include "util_env.hpp"

#include <cstdlib>

std::string util_env::getenv(const char* name, const char* default_value) {
  if (const char* env = std::getenv(name)) { return std::string{env}; }

  return std::string{default_value};
}
