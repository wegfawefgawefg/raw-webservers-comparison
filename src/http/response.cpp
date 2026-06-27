#include "http/response.hpp"

#include <sstream>
#include <utility>

namespace http {
namespace {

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

}  // namespace

std::string json_array(const std::vector<std::string>& values) {
  std::string out = "[";
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i != 0) out += ",";
    out += json_escape(values[i]);
  }
  out += "]";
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

}  // namespace http
