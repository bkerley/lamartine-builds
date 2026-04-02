#pragma once

#include "base.hpp"

namespace tpl {
class Index : public Base {
public:
  void header() override;
  void render() override;
};
} // namespace tpl