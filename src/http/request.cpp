#include "server/http/request.h"

#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "server/http/types.h"

namespace server::http {
Request::Request(Method method, std::string target, Version version) noexcept
    : Request{RequestLine{method, std::move(target), version}} {}

Request::Request(RequestLine request_line) noexcept : request_line_{std::move(request_line)} {}

void Request::set_header(std::string name, std::string value) {
  headers_.set(Header{std::move(name), std::move(value)});
}

void Request::set_header(Header header) { headers_.set(std::move(header)); }

void Request::set_body(std::string body) { body_ = std::move(body); }

std::span<const Header> Request::get_headers() const noexcept { return headers_.entries(); }

std::string_view Request::get_target() const noexcept { return request_line_.target; }

std::string_view Request::get_path() const noexcept {
  const auto query_pos = request_line_.target.find('?');

  return std::string_view{request_line_.target}.substr(0, query_pos);
}

std::string_view Request::get_query() const noexcept {
  const auto query_pos = request_line_.target.find('?');

  if(query_pos == std::string::npos) {
    return {};
  }

  return std::string_view{request_line_.target}.substr(query_pos + 1);
}

std::string_view Request::get_body() const noexcept { return body_; }

Method Request::get_method() const noexcept { return request_line_.method; }

Version Request::get_version() const noexcept { return request_line_.version; }
}  // namespace server::http
