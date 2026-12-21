#ifndef SERVER_HTTP_RESPONSE_H
#define SERVER_HTTP_RESPONSE_H

#include <string>

#include "server/http/headers.h"

namespace server::http {
// Builds an HTTP response and serializes it into bytes for the socket layer.
class Response {
 private:
  Headers headers_;
  std::string body_;
  Status status_;
  Version version_;

 public:
  explicit Response(Status status, Version version = Version::http_1_1);

  void set_header(std::string name, std::string value);
  void set_body(std::string body);
  [[nodiscard]] std::string to_string() const;
};
}  // namespace server::http

#endif
