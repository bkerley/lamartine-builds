#pragma once

#include <memory>

#include "map.hpp"

namespace doom {
class SvgWriterImpl;

class SvgWriter {
public:
  SvgWriter(doom::Map& map, const std::string& filename);
  ~SvgWriter();

  void write();

private:
  std::unique_ptr<SvgWriterImpl> impl;
};
} // namespace doom
