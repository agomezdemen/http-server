#ifndef SERVER_NET_TCP_LISTENER_H
#define SERVER_NET_TCP_LISTENER_H
#include <sys/socket.h>

#include <optional>

#include "server/net/endpoint.h"
#include "server/net/tcp_connection.h"
#include "server/platform/fd.h"

namespace server::net {

// Owns a listening TCP socket for one endpoint.
// accept() returns a nonblocking TcpConnection or nullopt when the queue is empty.
class TcpListener {
 private:
  Endpoint ep_;
  platform::Fd sfd_;

 public:
  explicit TcpListener(Endpoint ep, int backlog = SOMAXCONN);

  TcpListener(const TcpListener&) = delete;
  TcpListener& operator=(const TcpListener&) = delete;
  TcpListener(TcpListener&&) noexcept = default;
  TcpListener& operator=(TcpListener&&) noexcept = default;

  std::optional<TcpConnection> accept();

  int fd() const noexcept;
  const Endpoint& endpoint() const noexcept;

  // Useful when binding to port 0 and letting the OS pick an open port.
  unsigned short bound_port() const;

  bool valid() const noexcept;
};

}  // namespace server::net

#endif
