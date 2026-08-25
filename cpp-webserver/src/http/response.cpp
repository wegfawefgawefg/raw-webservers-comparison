#include "http/response.hpp"

#include <utility>

namespace http {
namespace {

std::string reason_phrase(int status) {
  switch (status) {
    case 200: return "OK";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    default: return "OK";
  }
}

}  // namespace

std::string serialize_response(const Response& response) {
  std::string out = "HTTP/1.1 ";
  out += std::to_string(response.status);
  out += " ";
  out += reason_phrase(response.status);
  out += "\r\n";
  out += "Server: cpp-webserver\r\n";
  out += "Connection: close\r\n";
  out += "Content-Type: ";
  out += response.content_type;
  out += "\r\n";
  out += "Content-Length: ";
  out += std::to_string(response.body.size());
  out += "\r\n\r\n";
  out += response.body;
  return out;
}

Response html(int status, std::string body) {
  return {status, "text/html; charset=utf-8", std::move(body)};
}

Response json(int status, std::string body) {
  return {status, "application/json", std::move(body)};
}

}  // namespace http
