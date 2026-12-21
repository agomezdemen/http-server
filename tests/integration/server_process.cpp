#include "integration/server_process.h"

#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <charconv>
#include <csignal>
#include <stdexcept>
#include <string_view>
#include <system_error>

namespace test::integration {
ServerProcess::ServerProcess(const char* executable) {
  int pipe_fds[2]{};
  if(::pipe(pipe_fds) == -1) {
    throw std::system_error{errno, std::generic_category(), "pipe"};
  }
  pid_ = ::fork();
  if(pid_ == 0) {
    ::close(pipe_fds[0]);
    if(::dup2(pipe_fds[1], STDOUT_FILENO) == -1) {
      ::_exit(126);
    }
    ::close(pipe_fds[1]);
    ::execl(executable, executable, "0", static_cast<char*>(nullptr));
    ::_exit(127);
  }
  const int error = errno;
  ::close(pipe_fds[1]);
  if(pid_ == -1) {
    ::close(pipe_fds[0]);
    throw std::system_error{error, std::generic_category(), "fork"};
  }
  output_ = pipe_fds[0];
}

ServerProcess::~ServerProcess() {
  ::kill(pid_, SIGTERM);
  while(::waitpid(pid_, nullptr, 0) == -1 && errno == EINTR) {
  }
  ::close(output_);
}

std::uint16_t ServerProcess::wait_for_port() const {
  pollfd descriptor{output_, POLLIN, 0};
  if(::poll(&descriptor, 1, 2000) <= 0) {
    throw std::runtime_error{"server startup timed out"};
  }
  char buffer[128]{};
  const auto size = ::read(output_, buffer, sizeof(buffer));
  if(size <= 0) {
    throw std::runtime_error{"server exited before listening"};
  }
  std::string_view message{buffer, static_cast<std::size_t>(size)};
  constexpr std::string_view prefix = "Listening on 127.0.0.1:";
  if(!message.starts_with(prefix)) {
    throw std::runtime_error{"unexpected startup message"};
  }
  message.remove_prefix(prefix.size());
  std::uint16_t port = 0;
  const auto [end, error] = std::from_chars(message.data(), message.data() + message.size(), port);
  if(error != std::errc{} || port == 0 || end == message.data() + message.size() || *end != '\n') {
    throw std::runtime_error{"invalid server port"};
  }
  return port;
}
}  // namespace test::integration
