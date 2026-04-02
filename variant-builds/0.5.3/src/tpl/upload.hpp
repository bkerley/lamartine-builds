#pragma once

#include <string>
#include <vector>

#include "base.hpp"

namespace tpl {
class Upload : public Base {
public:
  void header() override;
  void render() override;

private:
  std::vector<std::string> response_body;
};
} // namespace tpl
