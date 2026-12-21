# Modern C++ HTTP Server

[![CI](https://github.com/agomezdemen/http-server/actions/workflows/ci.yml/badge.svg)](https://github.com/agomezdemen/http-server/actions/workflows/ci.yml)

A single-threaded C++23 HTTP/1.1 server for Linux. It uses nonblocking TCP sockets and
level-triggered `epoll` to serve multiple clients. The project explores resource ownership,
incremental parsing, and event-driven I/O without a networking framework.

## Build and run

Use CMake 3.28 or newer, a C++23 compiler and standard library with `<print>` support,
and Catch2 3 for the default test build. CI uses GCC 16.

```bash
cmake --preset prototype
cmake --build --preset prototype --parallel
./out/build/prototype/http_server 8080
```

The executable binds to IPv4 loopback. Pass port `0` to let Linux choose a free port.
The server prints its listening address at startup.

```bash
curl -i http://127.0.0.1:8080/
curl -i 'http://127.0.0.1:8080/health?check=1'
```

| Request | Status | Body |
| --- | --- | --- |
| `GET /` | 200 | `Hello world!` |
| `GET /health` | 200 | `OK` |
| Unregistered method and path combination | 404 | `Not Found` |
| Invalid or oversized request | 400 | `Bad Request` |

Routes match a recognized method and the path before the query string.
Each connection serves one request and sends `Connection: close`.

## Tests

```bash
ctest --preset prototype --output-on-failure
ctest --preset prototype -R '^integration:' --repeat until-fail:10
```

The unit tests mirror the `platform`, `net`, and `http` directories. Integration tests launch
the executable on OS-assigned ports. A separate test server exercises large responses and
short idle timeouts without adding routes to the application.

For AddressSanitizer, UndefinedBehaviorSanitizer, and strict compiler warnings, run

```bash
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
```

## Benchmarks

Install the optional `nlohmann_json` CMake package to build the parser benchmarks.
The arguments specify iterations per sample and sample count.

```bash
cmake --preset release -DHTTP_BUILD_BENCHMARKS=ON
cmake --build --preset release --parallel
./out/build/release/benchmarks/http_server_benchmarks 10000 20
```

The runner validates each workload before timing it. It reuses batches of up to 64 parsers
and excludes resets from timing. The lifecycle case includes construction and destruction.
Percentiles summarize per-operation averages across samples. Use fresh baselines when
comparing with the older one-parser-per-iteration runner.

Run `bash benchmarks/scripts/run_perf.sh` from the repository root for a Linux perf recording.
For an end-to-end load test, start the server on port 8080 and run
`bash benchmarks/scripts/run_wrk.sh` with wrk installed. Check the script's connection counts
and file descriptor requirements before running the full sweep. Results go to
`benchmarks/results/` and are ignored by Git.

## Scope and limits

- Request line and headers together may occupy up to 16 KiB, including the final blank line.
- Bodies use a single case-insensitive `Content-Length` up to 1 MiB. Duplicate lengths and
  `Transfer-Encoding` are rejected.
- The server expires idle connections after 30 seconds by default. Successful reads and
  writes restart the idle timer. There is no absolute request deadline.
- Handlers run synchronously. A slow handler delays other clients.
- Persistent connections, pipelining, TLS, and worker threads remain future work.

This is a learning project with partial HTTP/1.1 support. See the
[architecture notes](docs/architecture.md) for the connection lifecycle and code conventions.
