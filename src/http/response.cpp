#include "server/http/response.h"

#include <string>
#include <utility>

namespace server::http {

Response::Response(Status status, Version version) : status_{status}, version_{version} {}

void Response::set_header(std::string name, std::string value) {
  headers_.set(Header{std::move(name), std::move(value)});
}

void Response::set_body(std::string body) { body_ = std::move(body); }

std::string Response::to_string() const {
  std::string response;

  // Serialize the start line first, followed by user headers and body metadata.
  response += server::http::to_string(version_);
  response += ' ';
  response += std::to_string(status_code(status_));
  response += ' ';
  response.append(server::http::to_string(status_));
  response += "\r\n";

  for(const auto& header : headers_.entries()) {
    if(header_name_equal(header.name, "Content-Length")) {
      continue;
    }
    response += header.name;
    response += ": ";
    response += header.value;
    response += "\r\n";
  }

  response += "Content-Length: ";
  response += std::to_string(body_.size());
  response += "\r\n";

  response += "\r\n";
  response += body_;

  return response;
}

}  // namespace server::http
