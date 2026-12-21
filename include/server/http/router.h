#ifndef SERVER_HTTP_ROUTER_H
#define SERVER_HTTP_ROUTER_H

#include <compare>
#include <functional>
#include <map>
#include <optional>
#include <string>

#include "server/http/request.h"
#include "server/http/response.h"
#include "server/http/types.h"

namespace server::http {
class Router {
 private:
  using Handler = std::function<Response(const Request&)>;

  struct RouteKey {
    Method method;
    std::string path;

    auto operator<=>(const RouteKey&) const = default;
  };

  std::map<RouteKey, Handler> routes_;

 public:
  bool add_route(Method method, std::string path, Handler handler);
  std::optional<Response> route(const Request& request) const;
};
}  // namespace server::http

#endif
