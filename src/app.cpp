#include "app.hpp"

#include "http/response.hpp"

#include <ctime>
#include <map>
#include <string>

namespace {

std::string utc_now() {
  std::time_t now = std::time(nullptr);
  std::tm tm{};
  gmtime_r(&now, &tm);

  char buffer[32]{};
  std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &tm);
  return buffer;
}

}  // namespace

http::Router build_router() {
  http::Router router;

  router.get("/", [](const http::Request&) {
    return http::html(200, R"(<!doctype html>
<html>
  <head>
    <meta charset="utf-8">
    <title>cpp-webserver</title>
    <style>
      body { font: 16px/1.45 system-ui, sans-serif; margin: 40px; max-width: 760px; }
      code { background: #eee; padding: 2px 5px; border-radius: 4px; }
      li { margin: 8px 0; }
    </style>
  </head>
  <body>
    <h1>cpp-webserver</h1>
    <p>A tiny dependency-free C++ HTTP server using POSIX sockets.</p>
    <ul>
      <li><a href="/health"><code>/health</code></a></li>
      <li><a href="/time"><code>/time</code></a></li>
      <li><a href="/echo?name=vega"><code>/echo?name=vega</code></a></li>
      <li><a href="/routes"><code>/routes</code></a></li>
    </ul>
  </body>
</html>
)");
  });

  router.get("/health", [](const http::Request&) {
    return http::json(200, R"({"language":"C++","ok":true})");
  });

  router.get("/time", [](const http::Request&) {
    return http::json(200, http::json_object({
        {"utc", utc_now()},
        {"epoch", std::to_string(std::time(nullptr))},
    }));
  });

  router.get("/echo", [](const http::Request& request) {
    const auto found = request.query.find("name");
    const std::string name = found == request.query.end() ? "somebody" : found->second;
    return http::json(200, http::json_object({
        {"message", "hello, " + name},
    }));
  });

  router.get("/routes", [](const http::Request&) {
    return http::json(200, std::string("{\"routes\":") + http::json_array({
        "GET /",
        "GET /echo",
        "GET /health",
        "GET /routes",
        "GET /time",
    }) + "}");
  });

  return router;
}
