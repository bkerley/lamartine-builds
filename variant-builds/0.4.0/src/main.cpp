// i hate that i have to do this before including crow
#include "share_finder.hpp"
#define CROW_STATIC_DIRECTORY share_finder::find_static_path()
#include <crow.h>
#include <crow/middlewares/cookie_parser.h>

#include <atomic>
#include <csignal>

#include "app_t.hpp"
#include "render_tpl.hpp"
#include "session.hpp"
#include "tpl/index.hpp"
#include "tpl/map.hpp"
#include "tpl/upload.hpp"
#include "util_env.hpp"
#include "var_finder.hpp"
#include "watcher.hpp"

// Global variables for signal handling
std::atomic_bool shutdown_requested{false};
Watcher* global_watcher = nullptr;
app_t* global_app = nullptr;

void signal_handler(int signal) {
  if (signal == SIGINT || signal == SIGTERM) {
    CROW_LOG_INFO << "Shutdown signal received, stopping gracefully...";
    shutdown_requested = true;

    if (global_watcher) { global_watcher->stop(); }

    if (global_app) { global_app->stop(); }
  }
}

int main() {
  app_t app;
  Watcher w = Watcher(var_finder::find_var_path());

  // Set up global pointers for signal handler
  global_watcher = &w;
  global_app = &app;

  // Install signal handlers
  std::signal(SIGINT, signal_handler);
  std::signal(SIGTERM, signal_handler);

  w.start();

  crow::mustache::set_global_base(share_finder::find_views_path());

  CROW_LOG_INFO << "main is thread " << gettid();

  CROW_ROUTE(app, "/")(render_tpl<tpl::Index>(app));
  CROW_ROUTE(app, "/upload")
      .methods("POST"_method)(render_tpl<tpl::Upload>(app));
  CROW_ROUTE(app, "/map/<string>")
      .methods("GET"_method)([&app](const crow::request& req,
                                    crow::response& res, std::string filename) {
        tpl::Map map_template;
        map_template.set_app(app);
        map_template.set_request(req);
        map_template.set_response(res);
        map_template.set_map_name(filename);
        map_template.header();
        map_template.render();
      });

  app.port(8080).multithreaded().run();

  // Clean up
  w.stop();
  CROW_LOG_INFO << "Application shutdown complete";

  return 0;
}