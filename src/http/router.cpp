#include "server/http/router.h"

#include <utility>

namespace server::http {
bool Router::add_route(Method method, std::string path, Handler handler) {
  RouteKey key{method, std::move(path)};

  return routes_.try_emplace(std::move(key), std::move(handler)).second;
}

std::optional<Response> Router::route(const Request& request) const {
  RouteKey key{request.get_method(), std::string{request.get_path()}};

  const auto route_it = routes_.find(key);

  if(route_it == routes_.end()) {
    return std::nullopt;
  }

  return route_it->second(request);
}
}  // namespace server::http
