#ifndef INTEGRATION_HTTP_CLIENT_H
#define INTEGRATION_HTTP_CLIENT_H

#include <cstdint>
#include <string>
#include <string_view>

namespace test::integration {
class HttpClient {
 private:
  int sfd_ = -1;

 public:
  HttpClient(std::string_view host, std::uint16_t port);
  ~HttpClient();

  void send_all(std::string_view bytes);
  std::string receive_all();
  std::string send_request(std::string_view request);

  HttpClient(const HttpClient& client) = delete;
  HttpClient& operator=(const HttpClient& client) = delete;

  HttpClient(HttpClient&& client) = delete;
  HttpClient& operator=(HttpClient&& client) = delete;
};
}  // namespace test::integration

#endif
