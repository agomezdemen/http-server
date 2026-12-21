#ifndef SERVER_PLATFORM_EPOLL_H
#define SERVER_PLATFORM_EPOLL_H

#include <sys/epoll.h>

#include <cstddef>
#include <cstdint>
#include <span>

#include "server/platform/fd.h"

namespace server::platform {

class Epoll {
 private:
  Fd fd_;

 public:
  Epoll();

  void add(int fd, std::uint32_t events);
  void modify(int fd, std::uint32_t events);
  void remove(int fd);

  std::size_t wait(std::span<epoll_event> events, int timeout_ms = -1);
};

}  // namespace server::platform

#endif
