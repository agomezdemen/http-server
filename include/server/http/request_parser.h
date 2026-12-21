#ifndef SERVER_HTTP_REQUEST_PARSER_H
#define SERVER_HTTP_REQUEST_PARSER_H

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include "server/http/request.h"

namespace server::http {
enum class ParseStatus { complete, need_more_data, invalid };

class RequestParser {
  enum class State { request_line, headers, body, complete, error };
  std::string buffer_;
  std::size_t cursor_ = 0;
  State state_ = State::request_line;
  std::optional<Request> request_;
  std::optional<std::size_t> expected_body_size_;

  bool process_header(std::string_view line);
  ParseStatus invalid();
  std::string_view remaining_buffer() const noexcept;

 public:
  static constexpr std::size_t max_header_bytes = 16 * 1024;
  static constexpr std::size_t max_body_bytes = 1024 * 1024;

  [[nodiscard]] ParseStatus consume(std::string_view bytes);
  [[nodiscard]] std::optional<Request> take_request();
  [[nodiscard]] bool is_buffer_empty() const noexcept;
  void reset();
};
}  // namespace server::http
#endif
