#include "server/http_server.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <print>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace server {
HttpServer::HttpServer(net::Endpoint endpoint, http::Router router, int backlog,
                       std::chrono::milliseconds idle_timeout)
    : listener_{std::move(endpoint), backlog},
      router_{std::move(router)},
      idle_timeout_{idle_timeout} {
  if(idle_timeout_ <= std::chrono::milliseconds::zero()) {
    throw std::invalid_argument{"idle timeout must be positive"};
  }
  epoll_.add(listener_.fd(), EPOLLIN);
}

void HttpServer::accept_connections() {
  while(auto connection = listener_.accept()) {
    const int fd = connection->fd();
    epoll_.add(fd, EPOLLIN);
    connections_.try_emplace(fd, ConnectionState{std::move(*connection)});
  }
}

http::Response HttpServer::build_response(http::RequestParser& parser) {
  auto request = parser.take_request();
  if(!request) {
    http::Response response{http::Status::bad_request};
    response.set_body("Bad Request");
    return response;
  }
  if(auto response = router_.route(*request)) {
    return std::move(*response);
  }
  http::Response response{http::Status::not_found};
  response.set_body("Not Found");
  return response;
}

HttpServer::Phase HttpServer::read_request(ConnectionState& state) {
  std::array<char, 4096> buffer{};
  while(auto count = state.connection.read(buffer)) {
    if(*count == 0) {
      return Phase::closing;
    }
    state.last_activity = Clock::now();
    if(state.parser.consume({buffer.data(), *count}) == http::ParseStatus::need_more_data) {
      continue;
    }

    auto response = build_response(state.parser);
    response.set_header("Connection", "close");
    state.output = response.to_string();
    return Phase::writing;
  }
  return Phase::reading;
}

HttpServer::Phase HttpServer::write_response(ConnectionState& state) {
  while(state.write_offset < state.output.size()) {
    const auto remaining = std::string_view{state.output}.substr(state.write_offset);
    const auto count = state.connection.write(remaining);
    if(!count) {
      return Phase::writing;
    }
    if(*count == 0) {
      return Phase::closing;
    }
    state.write_offset += *count;
    state.last_activity = Clock::now();
  }
  return Phase::closing;
}

void HttpServer::handle_client_event(int fd, std::uint32_t flags) {
  const auto it = connections_.find(fd);
  if(it == connections_.end()) {
    return;
  }
  auto& state = it->second;
  const bool was_reading = state.phase == Phase::reading;
  try {
    if(flags & EPOLLERR) {
      state.phase = Phase::closing;
    } else if(was_reading && (flags & (EPOLLIN | EPOLLHUP))) {
      state.phase = read_request(state);
    }

    // Try the first write immediately. Subscribe to EPOLLOUT only if it stalls.
    if(state.phase == Phase::writing && (was_reading || (flags & EPOLLOUT))) {
      state.phase = write_response(state);
      if(was_reading && state.phase == Phase::writing) {
        epoll_.modify(fd, EPOLLOUT);
      }
    }
  } catch(const std::exception& error) {
    std::println(stderr, "connection error: {}", error.what());
    state.phase = Phase::closing;
  }
  // Erasing the owner closes the socket and removes its epoll registration.
  if(state.phase == Phase::closing || (flags & EPOLLHUP)) {
    connections_.erase(it);
  }
}

void HttpServer::expire_idle_connections() {
  const auto cutoff = Clock::now() - idle_timeout_;
  std::erase_if(connections_,
                [cutoff](const auto& entry) { return entry.second.last_activity <= cutoff; });
}

void HttpServer::run() {
  std::println("Listening on {}:{}", listener_.endpoint().host(), listener_.bound_port());
  std::fflush(stdout);
  std::array<epoll_event, 64> events{};
  const auto interval = std::min(idle_timeout_, std::chrono::milliseconds{1000});
  auto next_check = Clock::now() + interval;
  while(true) {
    const auto remaining = std::chrono::ceil<std::chrono::milliseconds>(next_check - Clock::now());
    const auto count = epoll_.wait(
        events, static_cast<int>(std::max(remaining, std::chrono::milliseconds::zero()).count()));
    for(std::size_t i = 0; i < count; ++i) {
      const auto& event = events[i];
      if(event.data.fd == listener_.fd()) {
        accept_connections();
      } else {
        handle_client_event(event.data.fd, event.events);
      }
    }
    if(Clock::now() >= next_check) {
      expire_idle_connections();
      next_check = Clock::now() + interval;
    }
  }
}
}  // namespace server
