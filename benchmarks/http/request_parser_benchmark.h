#ifndef HTTP_REQUEST_PARSER_BENCHMARK_H
#define HTTP_REQUEST_PARSER_BENCHMARK_H
#include <cstddef>

#include "core/benchmark_result.h"
namespace benchmark {
BenchmarkResult run_parser_benchmarks(std::size_t iterations, std::size_t samples);
}
#endif
