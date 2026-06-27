#pragma once

#include "http/request.hpp"
#include "http/response.hpp"

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace http {

using Handler = std::function<Response(const Request&)>;

class Router {
 public:
  void get(std::string path, Handler handler);

  Response dispatch(const Request& request) const;
  std::vector<std::string> list() const;

 private:
  std::unordered_map<std::string, Handler> routes_;
};

}  // namespace http
