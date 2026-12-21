#include "server/http/request_parser.h"

#include <charconv>
#include <utility>

#include "server/http/request_grammar.h"

namespace server::http {
namespace {
std::optional<std::size_t> parse_content_length(std::string_view value) {
  std::size_t length = 0;
  const auto end = value.data() + value.size();
  const auto [ptr, error] = std::from_chars(value.data(), end, length);
  if(error != std::errc{} || ptr != end || length > RequestParser::max_body_bytes) {
    return std::nullopt;
  }
  return length;
}
}  // namespace

bool RequestParser::process_header(std::string_view line) {
  auto header = parse_header(line);
  if(!header || header_name_equal(header->name, "Transfer-Encoding")) {
    return false;
  }
  if(header_name_equal(header->name, "Content-Length")) {
    if(expected_body_size_) {
      return false;
    }
    expected_body_size_ = parse_content_length(header->value);
    if(!expected_body_size_) {
      return false;
    }
  }
  request_->set_header(std::move(*header));
  return true;
}

ParseStatus RequestParser::invalid() {
  state_ = State::error;
  return ParseStatus::invalid;
}

ParseStatus RequestParser::consume(std::string_view bytes) {
  if(state_ == State::error) {
    return ParseStatus::invalid;
  }
  if(state_ == State::complete) {
    return ParseStatus::complete;
  }
  if(bytes.size() > max_header_bytes + max_body_bytes - buffer_.size()) {
    return invalid();
  }
  buffer_.append(bytes);

  while(state_ == State::request_line || state_ == State::headers) {
    const auto remaining = remaining_buffer();
    const auto end = remaining.find("\r\n");
    if(end == std::string_view::npos) {
      if(buffer_.size() >= max_header_bytes) {
        return invalid();
      }
      return ParseStatus::need_more_data;
    }
    const auto line = remaining.substr(0, end);
    cursor_ += end + 2;
    if(cursor_ > max_header_bytes) {
      return invalid();
    }

    if(state_ == State::request_line) {
      auto parsed = parse_request_line(line);
      if(!parsed) {
        return invalid();
      }
      request_.emplace(std::move(*parsed));
      state_ = State::headers;
    } else if(line.empty()) {
      state_ = State::body;
    } else if(!process_header(line)) {
      return invalid();
    }
  }

  const auto length = expected_body_size_.value_or(0);
  if(remaining_buffer().size() < length) {
    return ParseStatus::need_more_data;
  }
  if(length > 0) {
    request_->set_body(buffer_.substr(cursor_, length));
  }
  cursor_ += length;
  state_ = State::complete;
  return ParseStatus::complete;
}

std::optional<Request> RequestParser::take_request() {
  if(state_ != State::complete) {
    return std::nullopt;
  }
  return std::exchange(request_, std::nullopt);
}

void RequestParser::reset() {
  buffer_.clear();
  cursor_ = 0;
  state_ = State::request_line;
  request_.reset();
  expected_body_size_.reset();
}

std::string_view RequestParser::remaining_buffer() const noexcept {
  return std::string_view{buffer_}.substr(cursor_);
}

bool RequestParser::is_buffer_empty() const noexcept { return remaining_buffer().empty(); }
}  // namespace server::http
