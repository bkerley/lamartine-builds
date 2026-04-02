#pragma once

#include <string>
#include <vector>

#include "base.hpp"

namespace tpl {
class Map : public Base {
public:
  void header() override;
  void render() override;

  void set_map_name(const std::string& map_name_);

private:
  std::vector<std::string> response_body;
  std::string map_name;

  bool already_sent_response = false;
};
} // namespace tpl
