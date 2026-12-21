#ifndef SERVER_NET_TCP_CONNECTION_H
#define SERVER_NET_TCP_CONNECTION_H

#include <optional>
#include <span>
#include <string_view>

#include "server/net/endpoint.h"
#include "server/platform/fd.h"

namespace server::net {

// Owns one accepted stream socket. A missing result means the operation would block.
// A zero-byte read means EOF. Other socket errors throw std::system_error.
class TcpConnection {
 private:
  Endpoint peer_;     // Connected peer address.
  platform::Fd cfd_;  // Connected socket descriptor.

 public:
  TcpConnection(platform::Fd cfd, Endpoint peer);

  TcpConnection(const TcpConnection&) = delete;
  TcpConnection& operator=(const TcpConnection&) = delete;

  TcpConnection(TcpConnection&&) noexcept = default;
  TcpConnection& operator=(TcpConnection&&) noexcept = default;

  ~TcpConnection() noexcept = default;

  std::optional<std::size_t> read(std::span<char> buffer);
  std::optional<std::size_t> write(std::string_view data);

  int fd() const noexcept;
  const Endpoint& peer_endpoint() const noexcept;
  bool valid() const noexcept;
};

}  // namespace server::net

#endif
