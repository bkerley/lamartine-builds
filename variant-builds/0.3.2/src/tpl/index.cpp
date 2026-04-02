#include "index.hpp"

#include <crow/mustache.h>

using namespace tpl;

void Index::header() {
  set_csrf_token();
  content_type("text/html");
}

void Index::render() {
  auto t = crow::mustache::load("index.html.mustache");

  res->write(t.render(tpl_context).dump());

  res->end();
}