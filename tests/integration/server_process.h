#ifndef INTEGRATION_SERVER_PROCESS_H
#define INTEGRATION_SERVER_PROCESS_H
#include <sys/types.h>

#include <cstdint>

namespace test::integration {
class ServerProcess {
  pid_t pid_ = -1;
  int output_ = -1;

 public:
  explicit ServerProcess(const char* executable);
  ~ServerProcess();
  ServerProcess(const ServerProcess&) = delete;
  ServerProcess& operator=(const ServerProcess&) = delete;
  std::uint16_t wait_for_port() const;
};
}  // namespace test::integration
#endif
