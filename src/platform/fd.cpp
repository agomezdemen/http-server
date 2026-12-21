#include "server/platform/fd.h"

#include <unistd.h>

namespace server::platform {

Fd::Fd() noexcept : fd_{-1} {}

Fd::Fd(int input_fd) noexcept : fd_{input_fd} {}

Fd::Fd(Fd&& other) noexcept : fd_{other.fd_} {
  // Leave the moved-from object empty so only one wrapper closes the fd.
  other.fd_ = -1;
}

Fd& Fd::operator=(Fd&& other) noexcept {
  if(this != &other) {
    if(fd_ != -1) {
      ::close(fd_);
    }

    fd_ = other.fd_;
    other.fd_ = -1;
  }

  return *this;
}

Fd::~Fd() noexcept {
  if(fd_ != -1) {
    ::close(fd_);
  }
}

bool Fd::valid() const noexcept { return (fd_ != -1); }

int Fd::get() const noexcept { return fd_; }

int Fd::release() noexcept {
  int fd_copy = fd_;
  fd_ = -1;
  return fd_copy;
}

}  // namespace server::platform
