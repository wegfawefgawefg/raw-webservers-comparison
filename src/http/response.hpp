#pragma once

#include <string>

namespace http {

struct Response {
  int status = 200;
  std::string content_type = "text/plain; charset=utf-8";
  std::string body;
};

Response html(int status, std::string body);
Response json(int status, std::string body);

std::string serialize_response(const Response& response);

}  // namespace http
