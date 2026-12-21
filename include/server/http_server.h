#ifndef SERVER_HTTP_SERVER_H
#define SERVER_HTTP_SERVER_H

#include <chrono>
#include <cstdint>
#include <string>
#include <unordered_map>

#include "server/http/request_parser.h"
#include "server/http/router.h"
#include "server/net/tcp_listener.h"
#include "server/platform/epoll.h"

namespace server {
class HttpServer {
  using Clock = std::chrono::steady_clock;
  enum class Phase { reading, writing, closing };

  struct ConnectionState {
    net::TcpConnection connection;
    http::RequestParser parser{};
    std::string output{};
    std::size_t write_offset = 0;
    Phase phase = Phase::reading;
    Clock::time_point last_activity = Clock::now();
  };

  std::unordered_map<int, ConnectionState> connections_;
  net::TcpListener listener_;
  http::Router router_;
  platform::Epoll epoll_;
  std::chrono::milliseconds idle_timeout_;

  void accept_connections();
  void handle_client_event(int fd, std::uint32_t flags);
  Phase read_request(ConnectionState& state);
  http::Response build_response(http::RequestParser& parser);
  Phase write_response(ConnectionState& state);
  void expire_idle_connections();

 public:
  HttpServer(net::Endpoint endpoint, http::Router router, int backlog = SOMAXCONN,
             std::chrono::milliseconds idle_timeout = std::chrono::seconds{30});
  void run();
};
}  // namespace server
#endif
