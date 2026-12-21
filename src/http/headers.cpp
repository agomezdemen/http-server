#include "server/http/headers.h"

#include <algorithm>
#include <utility>

namespace server::http {
bool header_name_equal(std::string_view left, std::string_view right) noexcept {
  const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c; };
  return std::ranges::equal(left, right, {}, lower, lower);
}

void Headers::set(Header header) {
  for(auto& entry : entries_) {
    if(header_name_equal(entry.name, header.name)) {
      entry.value = std::move(header.value);
      return;
    }
  }
  entries_.push_back(std::move(header));
}
}  // namespace server::http
