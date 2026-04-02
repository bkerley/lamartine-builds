#pragma once

#include <crow/http_request.h>
#include <crow/http_response.h>

#include <functional>

#include "tpl/base.hpp"

template <typename T>
std::function<void(const crow::request&, crow::response&)>
render_tpl(app_t& app) {
  static_assert(std::is_base_of<tpl::Base, T>::value,
                "T must inherit from tpl::Base");
  return [&app](const crow::request& req, crow::response& resp) {
    CROW_LOG_INFO << "render_tpl in thread " << gettid();
    T tpl;
    tpl.set_app(app);
    tpl.set_request(req);
    tpl.set_response(resp);
    tpl.header();

    tpl.render();
  };
}