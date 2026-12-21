#ifndef CORE_STATISTICS_H
#define CORE_STATISTICS_H

#include "core/benchmark_result.h"

namespace benchmark {
struct BenchmarkStatistics {
  double mean;
  double median;
  double min;
  double max;
  double standard_deviation;
  double p95;
  double p99;
  double operations_per_second;
};

BenchmarkStatistics calculate_statistics(const BenchmarkCaseResult& result);
}  // namespace benchmark

#endif
