#include "app.hpp"
#include "net/server.hpp"

#include <csignal>

#include <atomic>
#include <charconv>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>
#include <string_view>

namespace {

std::atomic_bool running = true;

void handle_signal(int) {
  running = false;
}

std::string getenv_or(std::string_view key, std::string fallback) {
  const char* value = std::getenv(std::string(key).c_str());
  if (!value || value[0] == '\0') {
    return fallback;
  }
  return value;
}

int parse_int_env(std::string_view key, int fallback) {
  const char* value = std::getenv(std::string(key).c_str());
  if (!value) {
    return fallback;
  }

  int out = fallback;
  const std::string_view text(value);
  const auto result = std::from_chars(text.data(), text.data() + text.size(), out);
  if (result.ec != std::errc{}) {
    return fallback;
  }
  return out;
}

}  // namespace

int main() {
  std::signal(SIGINT, handle_signal);
  std::signal(SIGTERM, handle_signal);

  const std::string host = getenv_or("HOST", "127.0.0.1");
  const int port = parse_int_env("PORT", 8080);
  const http::Router router = build_router();

  try {
    net::Fd server = net::make_server(host, port);
    std::cout << "cpp-webserver listening on http://" << host << ':' << port << '\n';
    std::cout << "press Ctrl-C to stop\n";
    net::serve_forever(std::move(server), router, running);
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << '\n';
    std::cerr << "hint: set PORT=9000 or use scripts/run.sh to auto-pick a free port\n";
    return 1;
  }

  return 0;
}
