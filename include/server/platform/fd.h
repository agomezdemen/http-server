#ifndef SERVER_PLATFORM_FD_H
#define SERVER_PLATFORM_FD_H

namespace server::platform {

class Fd {
 private:
  int fd_;

 public:
  Fd() noexcept;
  explicit Fd(int fd) noexcept;

  Fd(Fd&& other) noexcept;
  Fd(const Fd&) = delete;

  Fd& operator=(const Fd&) = delete;
  Fd& operator=(Fd&& other) noexcept;

  ~Fd() noexcept;

  bool valid() const noexcept;
  int get() const noexcept;

  // Gives the raw descriptor back to the caller without closing it.
  int release() noexcept;
};

}  // namespace server::platform

#endif
