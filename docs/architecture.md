# Architecture

The `server_core` library contains the event loop, transport, Linux primitives, and HTTP
implementation. `src/main.cpp` parses the port, registers routes, and moves the router into
`HttpServer`. The application, unit tests, and optional benchmark runner reuse the library.

| Code | Owns |
| --- | --- |
| `server::platform` | Move-only descriptor ownership in `Fd` and Linux readiness registration in `Epoll` |
| `server::net` | IPv4 endpoints, listening sockets, and accepted TCP streams |
| `server::http` | Grammar, incremental parsing, headers, requests, responses, and route lookup |
| `server::HttpServer` | Event dispatch, per-client lifetime, output progress, and idle expiry |

HTTP code has no socket dependencies. The TCP classes use `Fd` and expose byte operations.
Only the server coordinates HTTP parsing with readiness notifications.

## Connection lifecycle

1. `run()` waits for events until the next idle check. `accept_connections()` drains the
   listener and registers each new descriptor for `EPOLLIN`.
2. Each connection owns its socket, parser, output string, write offset, phase, and last
   activity timestamp. `read_request()` feeds available bytes into the parser. A missing
   read result means the socket would block. A zero-byte read means EOF.
3. The parser advances through the request line, headers, and body. It returns
   `need_more_data`, `complete`, or `invalid`. A completed request can be taken once.
   Resetting a parser clears the entire buffer, including any remaining bytes.
4. `build_response()` routes the parsed request or creates a 400 or 404 response.
   The server sets `Connection: close`. Serialization computes the sole `Content-Length`
   from the body. Header replacement uses ASCII case-insensitive names.
5. The event loop attempts to write immediately. If the socket would block, it switches
   to `EPOLLOUT` and resumes from the saved offset. Completion, errors, or hangup lead
   to removal from the connection map. Destroying the socket closes the descriptor,
   which drops its epoll registration.
6. The loop scans for inactivity at most once per second with the default timeout.
   A shorter configured timeout also shortens the scan interval. Expiry can lag by one
   interval plus time spent processing events.

## Code conventions

Use PascalCase for types, snake_case for functions, local variables, enumerators, and
filenames, and a trailing underscore for private data members. Use include paths relative
to the target's include root. Keep namespace aliases out of public headers.

Write return types before function names. Use braces for object construction and
`=` for scalar values and computed results. The formatter uses two spaces, a 100-column
limit, and no space before control-statement parentheses.

```cpp
std::string serialize(const Response& response) {
  const auto bytes = response.to_string();
  if(bytes.empty()) {
    throw std::logic_error{"empty HTTP response"};
  }
  return bytes;
}
```

Run the formatting check from the repository root with

```bash
find include src tests benchmarks -type f \( -name '*.h' -o -name '*.cpp' \) \
  -exec clang-format --dry-run --Werror {} +
```
