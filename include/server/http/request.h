#ifndef SERVER_HTTP_REQUEST_H
#define SERVER_HTTP_REQUEST_H

#include <span>
#include <string>
#include <string_view>

#include "server/http/headers.h"

namespace server::http {
// Stores the structured pieces of an HTTP request once parsing is complete.
class Request {
 private:
  Headers headers_;
  std::string body_;
  RequestLine request_line_;

 public:
  explicit Request(Method method, std::string target, Version version) noexcept;
  explicit Request(RequestLine request_line) noexcept;

  void set_header(std::string name, std::string value);
  void set_header(Header header);
  void set_body(std::string body);
  [[nodiscard]] std::span<const Header> get_headers() const noexcept;
  [[nodiscard]] std::string_view get_target() const noexcept;
  [[nodiscard]] std::string_view get_path() const noexcept;
  [[nodiscard]] std::string_view get_query() const noexcept;
  [[nodiscard]] std::string_view get_body() const noexcept;
  [[nodiscard]] Method get_method() const noexcept;
  [[nodiscard]] Version get_version() const noexcept;
};
}  // namespace server::http

#endif
