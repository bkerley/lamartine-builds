#pragma once

#include <crow/http_request.h>
#include <crow/http_response.h>
#include <crow/query_string.h>

#include <optional>
#include <string>

#include "../app_t.hpp"
#include "../session.hpp"

namespace tpl {
class Base {
public:
  virtual void set_request(const crow::request& req) { this->req = req; }
  virtual void set_response(crow::response& res) { this->res = &res; }
  virtual void set_app(app_t& app) { this->app = &app; }

  virtual void header() = 0;
  virtual void render() = 0;

protected:
  Session session();
  void save_session(const Session& s);

  void set_csrf_token();
  bool check_csrf_token(std::string candidate);

  crow::query_string url_params() const;
  crow::query_string body_params() const;

  crow::request req;
  crow::response* res;
  app_t* app = nullptr;

  crow::mustache::context tpl_context;

  void error_response(int code, const std::string& message);

  void content_type(const std::string& type);

private:
  std::optional<Session> cached_session;
};
} // namespace tpl
