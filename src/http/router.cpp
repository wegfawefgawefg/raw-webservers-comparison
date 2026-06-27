#include "http/router.hpp"

#include <algorithm>
#include <utility>

namespace http {

void Router::get(std::string path, Handler handler) {
  routes_["GET " + path] = std::move(handler);
}

Response Router::dispatch(const Request& request) const {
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

std::vector<std::string> Router::list() const {
  std::vector<std::string> routes;
  routes.reserve(routes_.size());
  for (const auto& [route, _] : routes_) {
    routes.push_back(route);
  }
  std::sort(routes.begin(), routes.end());
  return routes;
}

}  // namespace http
