#include "core/statistics.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

namespace benchmark {
BenchmarkStatistics calculate_statistics(const BenchmarkCaseResult& result) {
  if(result.samples.empty() || result.iterations == 0) {
    return {};
  }

  std::vector<double> times;
  times.reserve(result.samples.size());
  for(const auto sample : result.samples) {
    times.push_back(static_cast<double>(sample.count()) / static_cast<double>(result.iterations));
  }
  std::ranges::sort(times);
  const auto count = static_cast<double>(times.size());
  const auto mean = std::accumulate(times.begin(), times.end(), 0.0) / count;
  double squared_deviations = 0.0;
  for(const double time : times) {
    const auto difference = time - mean;
    squared_deviations += difference * difference;
  }
  const auto percentile = [&](double fraction) {
    return times[static_cast<std::size_t>(std::ceil(fraction * count)) - 1];
  };
  return BenchmarkStatistics{
      .mean = mean,
      .median = std::midpoint(times[(times.size() - 1) / 2], times[times.size() / 2]),
      .min = times.front(),
      .max = times.back(),
      .standard_deviation = count > 1 ? std::sqrt(squared_deviations / (count - 1)) : 0.0,
      .p95 = percentile(0.95),
      .p99 = percentile(0.99),
      .operations_per_second = mean > 0.0 ? 1'000'000'000.0 / mean : 0.0};
}
}  // namespace benchmark
