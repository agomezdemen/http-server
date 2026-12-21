#ifndef SERVER_HTTP_HEADERS_H
#define SERVER_HTTP_HEADERS_H

#include <span>
#include <vector>

#include "server/http/types.h"

namespace server::http {
bool header_name_equal(std::string_view left, std::string_view right) noexcept;

class Headers {
  std::vector<Header> entries_;

 public:
  void set(Header header);
  std::span<const Header> entries() const noexcept { return entries_; }
};
}  // namespace server::http
#endif
