#include <charconv>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <format>
#include <fstream>
#include <nlohmann/json.hpp>
#include <print>
#include <string_view>
#include <system_error>

#include "core/statistics.h"
#include "http/request_parser_benchmark.h"

int main(int argc, char* argv[]) {
  if(argc != 3) {
    std::println("Usage: benchmark <iterations> <samples>");
    return 1;
  }

  const std::string_view arg_1{argv[1]};
  const std::string_view arg_2{argv[2]};

  std::size_t iterations = 0;
  std::size_t samples = 0;

  const auto [iter_ptr, iter_ec] =
      std::from_chars(arg_1.data(), arg_1.data() + arg_1.size(), iterations);

  if(iter_ec != std::errc{} || iter_ptr != arg_1.data() + arg_1.size()) {
    std::println("invalid iteration count");
    return 1;
  }

  const auto [smpl_ptr, smpl_ec] =
      std::from_chars(arg_2.data(), arg_2.data() + arg_2.size(), samples);

  if(smpl_ec != std::errc{} || smpl_ptr != arg_2.data() + arg_2.size()) {
    std::println("invalid sample count");
    return 1;
  }

  if(iterations == 0 || samples == 0) {
    std::println("arguments must be greater than 0");
    return 1;
  }

  const auto result = benchmark::run_parser_benchmarks(iterations, samples);

  const auto now = std::chrono::system_clock::now();
  const auto timestamp = std::format("{:%Y-%m-%d_%H-%M-%S}", now);

  const std::filesystem::path output_dir{std::filesystem::path{HTTP_SERVER_ROOT} / "benchmarks" /
                                         "results"};

  std::filesystem::create_directories(output_dir);

  auto filename = output_dir / std::format("benchmark_{}.json", timestamp);

  std::size_t suffix = 1;

  while(std::filesystem::exists(filename)) {
    filename = output_dir / std::format("benchmark_{}_{}.json", timestamp, suffix++);
  }

  nlohmann::json json{{"benchmark", result.name},
                      {"timestamp", std::format("{:%Y-%m-%d %H:%M:%S}", now)},
                      {"iterations", iterations},
                      {"samples", samples},
                      {"cases", nlohmann::json::array()}};

  std::println("{}", result.name);

  for(const auto& measurement : result.cases) {
    const auto case_stats = benchmark::calculate_statistics(measurement);

    std::println("name: {}", measurement.name);
    std::println("mean: {}", case_stats.mean);
    std::println("median: {}", case_stats.median);
    std::println("min: {}", case_stats.min);
    std::println("max: {}", case_stats.max);
    std::println("standard deviation: {}", case_stats.standard_deviation);
    std::println("p95: {}", case_stats.p95);
    std::println("p99: {}", case_stats.p99);
    std::println("operations per second: {}", case_stats.operations_per_second);

    json["cases"].push_back({{"name", measurement.name},
                             {"mean_ns", case_stats.mean},
                             {"median_ns", case_stats.median},
                             {"min_ns", case_stats.min},
                             {"max_ns", case_stats.max},
                             {"standard_deviation_ns", case_stats.standard_deviation},
                             {"p95_ns", case_stats.p95},
                             {"p99_ns", case_stats.p99},
                             {"operations_per_second", case_stats.operations_per_second}});
  }

  std::ofstream output{filename};

  if(!output) {
    std::println("failed to open {}", filename.string());
    return 1;
  }

  output << json.dump(2);

  std::println("\nresults written to {}", filename.string());

  return 0;
}
