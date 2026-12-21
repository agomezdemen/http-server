#include "server/net/tcp_connection.h"

#include <sys/socket.h>

#include <cerrno>
#include <optional>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace server::net {

TcpConnection::TcpConnection(platform::Fd cfd, Endpoint peer)
    : peer_{std::move(peer)}, cfd_{std::move(cfd)} {}

std::optional<std::size_t> TcpConnection::read(std::span<char> buffer) {
  if(buffer.empty()) {
    throw std::invalid_argument{"read buffer must not be empty"};
  }

  ssize_t n;
  do {
    n = ::recv(cfd_.get(), buffer.data(), buffer.size(), 0);
  } while(n == -1 && errno == EINTR);

  if(n == -1) {
    const auto err = errno;

    if(err == EAGAIN || err == EWOULDBLOCK) {
      return std::nullopt;
    }

    throw std::system_error{err, std::generic_category(), "recv failed"};
  }

  return static_cast<std::size_t>(n);
}

std::optional<std::size_t> TcpConnection::write(std::string_view data) {
  if(data.empty()) {
    return 0;
  }

  ssize_t n;
  do {
    n = ::send(cfd_.get(), data.data(), data.size(), MSG_NOSIGNAL);
  } while(n == -1 && errno == EINTR);

  if(n == -1) {
    const auto err = errno;

    if(err == EAGAIN || err == EWOULDBLOCK) {
      return std::nullopt;
    }

    throw std::system_error{err, std::generic_category(), "send failed"};
  }

  return static_cast<std::size_t>(n);
}

int TcpConnection::fd() const noexcept { return cfd_.get(); }

const Endpoint& TcpConnection::peer_endpoint() const noexcept { return peer_; }

bool TcpConnection::valid() const noexcept { return cfd_.valid(); }

}  // namespace server::net
