#pragma once

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace http {

struct Response {
  int status = 200;
  std::string content_type = "text/plain; charset=utf-8";
  std::string body;
};

Response html(int status, std::string body);
Response json(int status, std::string body);

std::string json_array(const std::vector<std::string>& values);
std::string json_object(const std::map<std::string, std::string>& values);
std::string serialize_response(const Response& response);

}  // namespace http
