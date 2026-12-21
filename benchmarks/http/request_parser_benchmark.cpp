#include "http/request_parser_benchmark.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

#include "server/http/request_parser.h"

namespace benchmark {
namespace {
constexpr std::string_view large_body_header{
    "POST /upload HTTP/1.1\r\n"
    "Host: localhost\r\n"
    "Content-Length: 65536\r\n"
    "\r\n"};

constexpr std::size_t large_body_size = 64 * 1024;
constexpr std::size_t body_chunk_size = 8 * 1024;

constexpr std::size_t large_body_request_size = large_body_header.size() + large_body_size;
constexpr std::size_t body_chunk_count = large_body_size / body_chunk_size;

constexpr std::array<char, large_body_request_size> make_large_body_request() {
  std::array<char, large_body_request_size> request{};

  for(auto i = 0uz; i < large_body_header.size(); ++i) {
    request[i] = large_body_header[i];
  }

  for(auto i = 0uz; i < large_body_size; ++i) {
    request[large_body_header.size() + i] = static_cast<char>('a' + (i % 26));
  }

  return request;
}

constexpr auto large_body_request = make_large_body_request();

constexpr std::array<std::string_view, body_chunk_count + 1> make_fragmented_body_request() {
  std::array<std::string_view, body_chunk_count + 1> chunks{};

  chunks[0] = std::string_view{large_body_request.data(), large_body_header.size()};

  for(auto i = 0uz; i < body_chunk_count; ++i) {
    chunks[i + 1] = std::string_view{
        large_body_request.data() + large_body_header.size() + (i * body_chunk_size),
        body_chunk_size};
  }

  return chunks;
}

constexpr auto fragmented_body_request = make_fragmented_body_request();
constexpr std::string_view complete_request{
    "GET / HTTP/1.1\r\n"
    "Host: localhost\r\n"
    "\r\n"};

constexpr std::array<std::string_view, 4> fragmented_request{"GET / HTTP/1.1\r\n", "Host: local",
                                                             "host\r\n", "\r\n"};

constexpr std::string_view malformed_request{
    "REI f http6\r\n"
    "something: 3920.53059.23\r\n"};

constexpr std::string_view request_with_body{
    "GET / HTTP/1.1\r\n"
    "Content-Length: 12\r\n"
    "\r\n"
    "Hello World!"};

constexpr std::string_view many_headers_request{
    "GET / HTTP/1.1\r\n"
    "Host: localhost\r\n"
    "User-Agent: http-server-benchmark\r\n"
    "Accept: text/html,application/json\r\n"
    "Accept-Language: en-US,en;q=0.9\r\n"
    "Accept-Encoding: gzip, deflate\r\n"
    "Connection: keep-alive\r\n"
    "Cache-Control: no-cache\r\n"
    "Pragma: no-cache\r\n"
    "Content-Type: application/json\r\n"
    "X-Request-Id: 123456789abcdef\r\n"
    "X-Forwarded-For: 127.0.0.1\r\n"
    "X-Forwarded-Proto: https\r\n"
    "X-Client-Version: 1.0.0\r\n"
    "X-Trace-Id: abcdef0123456789\r\n"
    "X-Session-Id: benchmark-session\r\n"
    "X-Feature-Flag: enabled\r\n"
    "X-Region: us-central\r\n"
    "X-Environment: benchmark\r\n"
    "X-Priority: high\r\n"
    "X-Custom-Header: custom-value\r\n"
    "\r\n"};

constexpr std::string_view long_target_request{
    "GET /api/v1/search/resources/items/benchmark/testing/path"
    "?query=modern-cpp-http-server"
    "&category=systems-programming"
    "&language=cpp"
    "&sort=performance"
    "&order=descending"
    "&limit=100"
    "&offset=1000"
    "&include=headers,body,metadata,statistics"
    "&benchmark=request-parser"
    "&architecture=x86-64"
    "&platform=linux"
    "&mode=stress-test"
    " HTTP/1.1\r\n"
    "Host: localhost\r\n"
    "\r\n"};

using server::http::ParseStatus;
using server::http::RequestParser;
using Clock = std::chrono::steady_clock;
}  // namespace

BenchmarkResult run_parser_benchmarks(std::size_t iterations, std::size_t samples) {
  BenchmarkResult result{"Parser benchmark", {}};
  // Bound retained request data independently of the iteration count.
  std::vector<RequestParser> parsers(std::min(iterations, 64uz));

  auto measure = [&](std::string name, auto workload,
                     ParseStatus expected = ParseStatus::complete) {
    RequestParser probe;
    if(workload(probe) != expected) {
      throw std::logic_error{"unexpected parser result for " + name};
    }
    BenchmarkCaseResult run{std::move(name), iterations, {}};
    run.samples.reserve(samples);
    for(std::size_t sample = 0; sample < samples; ++sample) {
      auto elapsed = Clock::duration::zero();
      for(std::size_t left = iterations; left > 0;) {
        const auto count = std::min(left, parsers.size());
        const auto start = Clock::now();
        for(std::size_t i = 0; i < count; ++i) {
          workload(parsers[i]);
        }
        elapsed += Clock::now() - start;
        for(std::size_t i = 0; i < count; ++i) {
          parsers[i].reset();
        }
        left -= count;
      }
      run.samples.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed));
    }
    result.cases.push_back(std::move(run));
  };

  auto whole = [](std::string_view input) {
    return [input](RequestParser& parser) { return parser.consume(input); };
  };
  auto fragmented = [](const auto& chunks) {
    return [&chunks](RequestParser& parser) {
      auto status = ParseStatus::need_more_data;
      for(auto chunk : chunks) {
        status = parser.consume(chunk);
      }
      return status;
    };
  };
  measure("lifecycle", [](RequestParser&) { return RequestParser{}.consume(complete_request); });
  measure("complete_request", whole(complete_request));
  measure("fragmented_request", fragmented(fragmented_request));
  measure("byte_by_byte_request", [](RequestParser& parser) {
    auto status = ParseStatus::need_more_data;
    for(const char& c : complete_request) {
      status = parser.consume({&c, 1});
    }
    return status;
  });
  measure("malformed_request", whole(malformed_request), ParseStatus::invalid);
  measure("request_with_body", whole(request_with_body));
  measure("many_headers", whole(many_headers_request));
  measure("large_body", whole({large_body_request.data(), large_body_request.size()}));
  measure("fragmented_body", fragmented(fragmented_body_request));
  measure("long_target", whole(long_target_request));
  return result;
}
}  // namespace benchmark
