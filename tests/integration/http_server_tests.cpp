#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <cstdint>
#include <string_view>

#include "integration/http_client.h"
#include "integration/server_process.h"

using test::integration::HttpClient;
using test::integration::ServerProcess;

namespace {
struct RunningServer {
  ServerProcess server{HTTP_SERVER_EXECUTABLE};
  std::uint16_t port = server.wait_for_port();
};
}  // namespace

TEST_CASE_METHOD(RunningServer, "server starts and listens", "[integration][process]") {
  REQUIRE(port > 0);
}

TEST_CASE_METHOD(RunningServer, "server responds to a valid GET request", "[integration][server]") {
  HttpClient client{"127.0.0.1", port};

  std::string_view request;
  SECTION("explicit close") {
    request = "GET / HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n";
  }
  SECTION("default HTTP/1.1 persistence") { request = "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n"; }
  SECTION("explicit keep-alive") {
    request = "GET / HTTP/1.1\r\nHost: localhost\r\nConnection: keep-alive\r\n\r\n";
  }

  const auto response = client.send_request(request);

  REQUIRE(response.starts_with("HTTP/1.1 200 OK\r\n"));
  REQUIRE(response.find("\r\nConnection: close\r\n") < response.find("\r\n\r\n"));
  REQUIRE(response.find("Content-Length: 12\r\n") != std::string::npos);
  REQUIRE(response.ends_with("\r\n\r\nHello world!"));
}

TEST_CASE_METHOD(RunningServer, "server handles multiple sequential connections",
                 "[integration][server]") {
  constexpr std::string_view request{
      "GET / HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n"};

  for(auto iteration = 0; iteration < 5; ++iteration) {
    INFO("connection: " << iteration);

    HttpClient client{"127.0.0.1", port};
    const auto response = client.send_request(request);

    REQUIRE(response.starts_with("HTTP/1.1 200 OK\r\n"));
    REQUIRE(response.find("Content-Length: 12\r\n") != std::string::npos);
    REQUIRE(response.ends_with("\r\n\r\nHello world!"));
  }
}

TEST_CASE_METHOD(RunningServer, "server responds with bad request to malformed HTTP",
                 "[integration][server]") {
  HttpClient client{"127.0.0.1", port};

  constexpr std::string_view request{"INVALID REQUEST\r\n\r\n"};
  const auto response = client.send_request(request);

  REQUIRE(response.starts_with("HTTP/1.1 400 Bad Request\r\n"));
  REQUIRE(response.find("\r\nConnection: close\r\n") < response.find("\r\n\r\n"));
  REQUIRE(response.find("Content-Length: 11\r\n") != std::string::npos);
  REQUIRE(response.ends_with("\r\n\r\nBad Request"));
}

TEST_CASE_METHOD(RunningServer, "server routes GET health", "[integration][server][router]") {
  HttpClient client{"127.0.0.1", port};

  const auto response = client.send_request("GET /health HTTP/1.1\r\nHost: localhost\r\n\r\n");

  REQUIRE(response ==
          "HTTP/1.1 200 OK\r\n"
          "Connection: close\r\n"
          "Content-Length: 2\r\n"
          "\r\n"
          "OK");
}

TEST_CASE_METHOD(RunningServer, "server ignores query string when routing",
                 "[integration][server][router]") {
  HttpClient client{"127.0.0.1", port};

  const auto response =
      client.send_request("GET /health?foo=bar HTTP/1.1\r\nHost: localhost\r\n\r\n");

  REQUIRE(response ==
          "HTTP/1.1 200 OK\r\n"
          "Connection: close\r\n"
          "Content-Length: 2\r\n"
          "\r\n"
          "OK");
}

TEST_CASE_METHOD(RunningServer, "server returns not found for unknown route",
                 "[integration][server][router]") {
  HttpClient client{"127.0.0.1", port};

  const auto response = client.send_request("GET /missing HTTP/1.1\r\nHost: localhost\r\n\r\n");

  REQUIRE(response ==
          "HTTP/1.1 404 Not Found\r\n"
          "Connection: close\r\n"
          "Content-Length: 9\r\n"
          "\r\n"
          "Not Found");
}

TEST_CASE_METHOD(RunningServer, "server serves another client while one connection is idle",
                 "[integration][server]") {
  HttpClient idle_client{"127.0.0.1", port};
  HttpClient active_client{"127.0.0.1", port};
  const auto response =
      active_client.send_request("GET /health HTTP/1.1\r\nHost: localhost\r\n\r\n");
  REQUIRE(response.starts_with("HTTP/1.1 200 OK\r\n"));
  REQUIRE(response.ends_with("\r\n\r\nOK"));

  const auto later_response =
      idle_client.send_request("GET /health HTTP/1.1\r\nHost: localhost\r\n\r\n");
  REQUIRE(later_response.starts_with("HTTP/1.1 200 OK\r\n"));
  REQUIRE(later_response.ends_with("\r\n\r\nOK"));
}

TEST_CASE_METHOD(RunningServer, "interleaved clients resume independent partial requests",
                 "[integration][server]") {
  HttpClient first{"127.0.0.1", port};
  HttpClient second{"127.0.0.1", port};
  first.send_all("GET /hea");
  second.send_all("GET / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 5\r\n\r\nab");
  HttpClient third{"127.0.0.1", port};
  REQUIRE(third.send_request("GET /missing HTTP/1.1\r\nHost: localhost\r\n\r\n")
              .starts_with("HTTP/1.1 404"));
  REQUIRE(second.send_request("cde").ends_with("\r\n\r\nHello world!"));
  REQUIRE(first.send_request("lth HTTP/1.1\r\nHost: localhost\r\n\r\n").ends_with("\r\n\r\nOK"));
}

TEST_CASE_METHOD(RunningServer, "server drops incomplete requests at EOF and keeps serving",
                 "[integration][server]") {
  HttpClient incomplete{"127.0.0.1", port};
  REQUIRE(incomplete.send_request("GET / HTTP/1.1\r\nContent-Length: 10\r\n\r\nabc").empty());
  HttpClient next{"127.0.0.1", port};
  REQUIRE(
      next.send_request("GET /health HTTP/1.1\r\nHost: localhost\r\n\r\n").ends_with("\r\n\r\nOK"));
}

TEST_CASE("idle partial request expires", "[integration][server]") {
  ServerProcess server{SLOW_CLIENT_SERVER};
  HttpClient client{"127.0.0.1", server.wait_for_port()};
  client.send_all("GET /lar");
  const auto start = std::chrono::steady_clock::now();
  REQUIRE(client.receive_all().empty());
  REQUIRE(std::chrono::steady_clock::now() - start >= std::chrono::milliseconds{400});
}

TEST_CASE("large response resumes while another client is served", "[integration][server]") {
  ServerProcess server{SLOW_CLIENT_SERVER};
  const auto port = server.wait_for_port();
  HttpClient slow{"127.0.0.1", port};
  slow.send_all("GET /large HTTP/1.1\r\nHost: localhost\r\n\r\n");
  HttpClient other{"127.0.0.1", port};
  REQUIRE(other.send_request("GET /missing HTTP/1.1\r\nHost: localhost\r\n\r\n")
              .starts_with("HTTP/1.1 404"));
  const auto response = slow.receive_all();
  constexpr std::string_view header =
      "HTTP/1.1 200 OK\r\nConnection: close\r\nContent-Length: 8388608\r\n\r\n";
  REQUIRE(response.starts_with(header));
  REQUIRE(response.size() == header.size() + 8388608);
  REQUIRE(response.find_first_not_of('x', header.size()) == std::string::npos);
}
