#include <utility>

#include "server/http_server.h"

int main() {
  namespace http = server::http;
  http::Router router;
  router.add_route(http::Method::get, "/large", [](const http::Request&) {
    http::Response response{http::Status::ok};
    response.set_body(std::string(8 * 1024 * 1024, 'x'));
    return response;
  });
  server::HttpServer server{
      {"127.0.0.1", 0}, std::move(router), SOMAXCONN, std::chrono::milliseconds{500}};
  server.run();
}
