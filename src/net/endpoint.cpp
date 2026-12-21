#include "server/net/endpoint.h"

#include <string>
#include <utility>

namespace server::net {

// Move the host string in so callers can pass either a literal or an owned string.
Endpoint::Endpoint(std::string host, std::uint16_t port) : host_{std::move(host)}, port_{port} {}

const std::string& Endpoint::host() const noexcept { return host_; }

uint16_t Endpoint::port() const noexcept { return port_; }

std::string Endpoint::to_string() const {
  // Used for logs and diagnostics; socket code still reads host and port separately.
  return host_ + ":" + std::to_string(port_);
}

}  // namespace server::net
