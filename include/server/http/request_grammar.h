#ifndef SERVER_HTTP_REQUEST_GRAMMAR_H
#define SERVER_HTTP_REQUEST_GRAMMAR_H

#include <cstdint>
#include <expected>
#include <string_view>

#include "server/http/types.h"

namespace server::http {

enum class GrammarError : std::uint8_t {
  empty_request_line,
  invalid_method,
  missing_separator,
  empty_target,
  invalid_target,
  invalid_version,
  missing_colon,
  empty_header,
  invalid_header_name,
  invalid_header_value,
};

[[nodiscard]]
std::expected<RequestLine, GrammarError> parse_request_line(std::string_view line);

[[nodiscard]]
std::expected<Header, GrammarError> parse_header(std::string_view header);

[[nodiscard]]
bool is_valid_header_name(std::string_view name) noexcept;

}  // namespace server::http

#endif
