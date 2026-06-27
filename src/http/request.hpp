#pragma once

#include <string>
#include <string_view>

namespace http {

struct Request {
  std::string method;
  std::string target;
  std::string path;
  std::string name;
};

Request parse_request(std::string_view raw);

}  // namespace http
