#ifndef CORE_BENCHMARK_RESULT_H
#define CORE_BENCHMARK_RESULT_H

#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

namespace benchmark {
struct BenchmarkCaseResult {
  std::string name;

  std::size_t iterations;

  std::vector<std::chrono::nanoseconds> samples;
};

struct BenchmarkResult {
  std::string name;
  std::vector<BenchmarkCaseResult> cases;
};
}  // namespace benchmark

#endif
