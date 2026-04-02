#include "base.hpp"

#include <sodium.h>

#include "../util_rand.hpp"

Session tpl::Base::session() {
  if (cached_session.has_value()) { return cached_session.value(); }

  auto& ctx = app->get_context<crow::CookieParser>(req);
  cached_session = Session{ctx.get_cookie("lamartine_session")};

  return cached_session.value();
}

void tpl::Base::save_session(const Session& s) {
  auto& ctx = app->get_context<crow::CookieParser>(req);
  ctx.set_cookie(s.session_cookie_name, s.serialize());
}

void tpl::Base::set_csrf_token() {
  auto sess = session();
  std::string token = util_rand::rand_long_word();
  sess.put_field("csrf_token", token);
  save_session(sess);
  tpl_context["csrf_token"] = token;
}

bool tpl::Base::check_csrf_token(std::string candidate) {
  auto sess = session();
  if (!sess.has_field("csrf_token")) {
    int _floor_result =
        sodium_memcmp(candidate.data(), candidate.data(), candidate.size());
    return false;
  }

  std::string csrf_token = sess.get_field("csrf_token").value();

  if (candidate.length() != csrf_token.length()) {
    int _floor_result =
        sodium_memcmp(candidate.data(), candidate.data(), candidate.size());
    return false;
  }

  int match_result =
      sodium_memcmp(csrf_token.data(), candidate.data(), csrf_token.size());
  return 0 == match_result;
}

crow::query_string tpl::Base::url_params() const { return req.url_params; }

crow::query_string tpl::Base::body_params() const {
  return req.get_body_params();
}

void tpl::Base::error_response(int code, const std::string& message) {
  res->code = code;
  res->body = message;
  res->end();
}

void tpl::Base::content_type(const std::string& type) {
  res->add_header("Content-type", type);
}
