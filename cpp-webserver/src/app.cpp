#include "app.hpp"

#include <ctime>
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

http::Response handle_request(const http::Request& request) {
  if (request.method != "GET") {
    return http::json(405, R"({"error":"method_not_allowed"})");
  }

  if (request.path == "/") {
    return http::html(200, R"(<!doctype html><html><head><meta charset="utf-8"><title>cpp-webserver</title></head><body><h1>cpp-webserver</h1><ul><li><a href="/health">/health</a></li><li><a href="/time">/time</a></li><li><a href="/echo?name=vega">/echo?name=vega</a></li><li><a href="/routes">/routes</a></li></ul></body></html>)");
  }

  if (request.path == "/health") {
    return http::json(200, R"({"language":"C++","ok":true})");
  }

  if (request.path == "/time") {
    const std::time_t now = std::time(nullptr);
    std::string body = R"({"epoch":")";
    body += std::to_string(now);
    body += R"(","utc":")";
    body += utc_now();
    body += R"("})";
    return http::json(200, body);
  }

  if (request.path == "/echo") {
    const std::string name = request.name.empty() ? "somebody" : request.name;
    std::string body = R"({"message":"hello, )";
    body += name;
    body += R"("})";
    return http::json(200, body);
  }

  if (request.path == "/routes") {
    return http::json(200, R"({"routes":["GET /","GET /echo","GET /health","GET /routes","GET /time"]})");
  }

  return http::json(404, R"({"error":"not_found"})");
}
