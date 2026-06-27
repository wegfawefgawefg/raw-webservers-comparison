#include <arpa/inet.h>
#include <csignal>
#include <cerrno>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <charconv>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

std::atomic_bool running = true;

void handle_signal(int) {
  running = false;
}

class Fd {
 public:
  Fd() = default;
  explicit Fd(int fd) : fd_(fd) {}

  Fd(const Fd&) = delete;
  Fd& operator=(const Fd&) = delete;

  Fd(Fd&& other) noexcept : fd_(std::exchange(other.fd_, -1)) {}

  Fd& operator=(Fd&& other) noexcept {
    if (this != &other) {
      close();
      fd_ = std::exchange(other.fd_, -1);
    }
    return *this;
  }

  ~Fd() {
    close();
  }

  int get() const {
    return fd_;
  }

  explicit operator bool() const {
    return fd_ >= 0;
  }

  void close() {
    if (fd_ >= 0) {
      ::close(fd_);
      fd_ = -1;
    }
  }

 private:
  int fd_ = -1;
};

struct Request {
  std::string method;
  std::string target;
  std::string path;
  std::map<std::string, std::string> query;
  std::map<std::string, std::string> headers;
};

struct Response {
  int status = 200;
  std::string content_type = "text/plain; charset=utf-8";
  std::string body;
};

using Handler = std::function<Response(const Request&)>;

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

std::string trim(std::string value) {
  auto is_space = [](unsigned char c) { return std::isspace(c); };
  value.erase(value.begin(), std::find_if(value.begin(), value.end(), [&](char c) { return !is_space(c); }));
  value.erase(std::find_if(value.rbegin(), value.rend(), [&](char c) { return !is_space(c); }).base(), value.end());
  return value;
}

int hex_value(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

std::string url_decode(std::string_view input) {
  std::string out;
  out.reserve(input.size());

  for (std::size_t i = 0; i < input.size(); ++i) {
    if (input[i] == '+') {
      out.push_back(' ');
    } else if (input[i] == '%' && i + 2 < input.size()) {
      const int high = hex_value(input[i + 1]);
      const int low = hex_value(input[i + 2]);
      if (high >= 0 && low >= 0) {
        out.push_back(static_cast<char>(high * 16 + low));
        i += 2;
      } else {
        out.push_back(input[i]);
      }
    } else {
      out.push_back(input[i]);
    }
  }

  return out;
}

std::map<std::string, std::string> parse_query(std::string_view query) {
  std::map<std::string, std::string> params;
  std::size_t start = 0;

  while (start <= query.size()) {
    const auto end = query.find('&', start);
    const auto pair = query.substr(start, end == std::string_view::npos ? query.size() - start : end - start);
    if (!pair.empty()) {
      const auto equals = pair.find('=');
      const auto key = pair.substr(0, equals);
      const auto value = equals == std::string_view::npos ? std::string_view{} : pair.substr(equals + 1);
      params[url_decode(key)] = url_decode(value);
    }
    if (end == std::string_view::npos) {
      break;
    }
    start = end + 1;
  }

  return params;
}

std::pair<std::string, std::map<std::string, std::string>> split_target(std::string_view target) {
  const auto question = target.find('?');
  if (question == std::string_view::npos) {
    return {std::string(target), {}};
  }
  return {
      std::string(target.substr(0, question)),
      parse_query(target.substr(question + 1)),
  };
}

std::optional<Request> parse_request(std::string_view raw) {
  const auto first_line_end = raw.find("\r\n");
  if (first_line_end == std::string_view::npos) {
    return std::nullopt;
  }

  std::istringstream first_line(std::string(raw.substr(0, first_line_end)));
  Request request;
  std::string version;
  first_line >> request.method >> request.target >> version;
  if (request.method.empty() || request.target.empty() || version.rfind("HTTP/", 0) != 0) {
    return std::nullopt;
  }

  auto [path, query] = split_target(request.target);
  request.path = std::move(path);
  request.query = std::move(query);

  std::size_t cursor = first_line_end + 2;
  while (cursor < raw.size()) {
    const auto end = raw.find("\r\n", cursor);
    if (end == std::string_view::npos || end == cursor) {
      break;
    }

    const auto line = raw.substr(cursor, end - cursor);
    const auto colon = line.find(':');
    if (colon != std::string_view::npos) {
      std::string key(line.substr(0, colon));
      std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return std::tolower(c); });
      request.headers[key] = trim(std::string(line.substr(colon + 1)));
    }
    cursor = end + 2;
  }

  return request;
}

std::string json_escape(std::string_view value) {
  std::string out = "\"";
  for (char c : value) {
    switch (c) {
      case '\\': out += "\\\\"; break;
      case '"': out += "\\\""; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default: out.push_back(c); break;
    }
  }
  out += "\"";
  return out;
}

std::string json_object(const std::map<std::string, std::string>& values) {
  std::string out = "{";
  bool first = true;
  for (const auto& [key, value] : values) {
    if (!first) out += ",";
    first = false;
    out += json_escape(key);
    out += ":";
    out += json_escape(value);
  }
  out += "}";
  return out;
}

std::string json_array(const std::vector<std::string>& values) {
  std::string out = "[";
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i != 0) out += ",";
    out += json_escape(values[i]);
  }
  out += "]";
  return out;
}

std::string reason_phrase(int status) {
  switch (status) {
    case 200: return "OK";
    case 400: return "Bad Request";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 500: return "Internal Server Error";
    default: return "OK";
  }
}

std::string serialize_response(const Response& response) {
  std::ostringstream out;
  out << "HTTP/1.1 " << response.status << ' ' << reason_phrase(response.status) << "\r\n";
  out << "Server: cpp-webserver\r\n";
  out << "Connection: close\r\n";
  out << "Content-Type: " << response.content_type << "\r\n";
  out << "Content-Length: " << response.body.size() << "\r\n";
  out << "\r\n";
  out << response.body;
  return out.str();
}

Response html(int status, std::string body) {
  return {status, "text/html; charset=utf-8", std::move(body)};
}

Response json(int status, std::string body) {
  return {status, "application/json", std::move(body)};
}

std::string utc_now() {
  std::time_t now = std::time(nullptr);
  std::tm tm{};
  gmtime_r(&now, &tm);

  char buffer[32]{};
  std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &tm);
  return buffer;
}

class Router {
 public:
  void get(std::string path, Handler handler) {
    routes_["GET " + path] = std::move(handler);
  }

  Response dispatch(const Request& request) const {
    if (request.method != "GET") {
      return json(405, json_object({
          {"error", "method_not_allowed"},
          {"method", request.method},
      }));
    }

    const auto found = routes_.find(request.method + " " + request.path);
    if (found == routes_.end()) {
      return json(404, json_object({
          {"error", "not_found"},
          {"path", request.path},
      }));
    }

    return found->second(request);
  }

  std::vector<std::string> list() const {
    std::vector<std::string> routes;
    routes.reserve(routes_.size());
    for (const auto& [route, _] : routes_) {
      routes.push_back(route);
    }
    std::sort(routes.begin(), routes.end());
    return routes;
  }

 private:
  std::unordered_map<std::string, Handler> routes_;
};

Router build_router() {
  Router router;

  router.get("/", [](const Request&) {
    return html(200, R"(<!doctype html>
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

  router.get("/health", [](const Request&) {
    return json(200, R"({"language":"C++","ok":true})");
  });

  router.get("/time", [](const Request&) {
    return json(200, json_object({
        {"utc", utc_now()},
        {"epoch", std::to_string(std::time(nullptr))},
    }));
  });

  router.get("/echo", [](const Request& request) {
    const auto found = request.query.find("name");
    const std::string name = found == request.query.end() ? "somebody" : found->second;
    return json(200, json_object({
        {"message", "hello, " + name},
    }));
  });

  router.get("/routes", [](const Request&) {
    return json(200, std::string("{\"routes\":") + json_array({
        "GET /",
        "GET /echo",
        "GET /health",
        "GET /routes",
        "GET /time",
    }) + "}");
  });

  return router;
}

Fd make_server(std::string_view host, int port) {
  Fd server(::socket(AF_INET, SOCK_STREAM, 0));
  if (!server) {
    throw std::runtime_error(std::string("socket failed: ") + std::strerror(errno));
  }

  int yes = 1;
  if (::setsockopt(server.get(), SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0) {
    throw std::runtime_error(std::string("setsockopt failed: ") + std::strerror(errno));
  }

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(static_cast<uint16_t>(port));
  if (::inet_pton(AF_INET, std::string(host).c_str(), &address.sin_addr) != 1) {
    throw std::runtime_error("invalid IPv4 host: " + std::string(host));
  }

  if (::bind(server.get(), reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
    throw std::runtime_error(std::string("bind failed: ") + std::strerror(errno));
  }

  if (::listen(server.get(), 64) < 0) {
    throw std::runtime_error(std::string("listen failed: ") + std::strerror(errno));
  }

  return server;
}

std::string read_request(int fd) {
  std::string raw;
  raw.reserve(4096);

  char buffer[1024]{};
  while (raw.find("\r\n\r\n") == std::string::npos && raw.size() < 16384) {
    const ssize_t count = ::recv(fd, buffer, sizeof(buffer), 0);
    if (count <= 0) {
      break;
    }
    raw.append(buffer, static_cast<std::size_t>(count));
  }

  return raw;
}

void send_all(int fd, std::string_view data) {
  while (!data.empty()) {
    const ssize_t sent = ::send(fd, data.data(), data.size(), MSG_NOSIGNAL);
    if (sent <= 0) {
      return;
    }
    data.remove_prefix(static_cast<std::size_t>(sent));
  }
}

void serve_client(Fd client, const Router& router) {
  const std::string raw = read_request(client.get());
  const auto request = parse_request(raw);
  const Response response = request
      ? router.dispatch(*request)
      : json(400, json_object({{"error", "bad_request"}}));

  send_all(client.get(), serialize_response(response));
}

}  // namespace

int main() {
  std::signal(SIGINT, handle_signal);
  std::signal(SIGTERM, handle_signal);

  const std::string host = getenv_or("HOST", "127.0.0.1");
  const int port = parse_int_env("PORT", 8080);
  const Router router = build_router();

  try {
    Fd server = make_server(host, port);
    std::cout << "cpp-webserver listening on http://" << host << ':' << port << '\n';
    std::cout << "press Ctrl-C to stop\n";

    while (running) {
      pollfd server_poll{
          .fd = server.get(),
          .events = POLLIN,
          .revents = 0,
      };
      const int poll_result = ::poll(&server_poll, 1, 200);
      if (poll_result < 0) {
        if (errno == EINTR) {
          continue;
        }
        std::cerr << "poll failed: " << std::strerror(errno) << '\n';
        continue;
      }
      if (poll_result == 0 || (server_poll.revents & POLLIN) == 0) {
        continue;
      }

      sockaddr_in client_addr{};
      socklen_t client_len = sizeof(client_addr);
      Fd client(::accept(server.get(), reinterpret_cast<sockaddr*>(&client_addr), &client_len));
      if (!client) {
        if (errno == EINTR) {
          continue;
        }
        std::cerr << "accept failed: " << std::strerror(errno) << '\n';
        continue;
      }
      serve_client(std::move(client), router);
    }
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << '\n';
    std::cerr << "hint: set PORT=9000 or use scripts/run.sh to auto-pick a free port\n";
    return 1;
  }

  return 0;
}
