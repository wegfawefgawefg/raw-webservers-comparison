#pragma once

#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace http {

struct Request {
  std::string method;
  std::string target;
  std::string path;
  std::map<std::string, std::string> query;
  std::map<std::string, std::string> headers;
};

std::optional<Request> parse_request(std::string_view raw);

}  // namespace http
