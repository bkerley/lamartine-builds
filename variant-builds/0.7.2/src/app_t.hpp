#pragma once

#include <crow.h>
#include <crow/middlewares/cookie_parser.h>

using app_t = crow::App<crow::CookieParser>;
