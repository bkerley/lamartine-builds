#pragma once

#include <string>

#include "map.hpp"

namespace doom {
class UdmfParser {
public:
  UdmfParser(const std::string& textmap);

  Map map;
};
}; // namespace doom
