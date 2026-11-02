// ============================================================================
// Unified Engineering Workbench - Multicore Performance Benchmark Header
//
// Purpose: Declares data structures, case generators, and execution harnesses
//          for comparing serial vs. multicore CPU-parallel execution of independent
//          1D thermal FEM simulations using standard C++17 concurrency.
//
// Concurrency Model:
//   - Uses std::thread and dynamic atomic work dispatching.
//   - Ensures thread-safe execution with zero shared mutable solver state.
//   - Guarantees deterministic result ordering matching case input indices.
//   - Enforces worker count <= std::thread::hardware_concurrency().
//   - Performs warm-up runs and measures median execution time over multiple repetitions.
// ============================================================================

#ifndef WORKBENCH_PARALLEL_BENCHMARK_HPP
#define WORKBENCH_PARALLEL_BENCHMARK_HPP

#include "thermal_fem.hpp"

#include <string>
#include <vector>
#include <cstdint>
#include <cstddef>

namespace workbench {
namespace benchmark {

// User-configurable benchmark parameters
struct BenchmarkConfig {
    int                 cases         = 100;        // Number of simulation cases (1 .. 2000)
    int                 elements      = 40;         // Finite element mesh size per case (5 .. 500)
    int                 repetitions   = 5;          // Timed runs per configuration (1 .. 20)
    int                 warmup_runs   = 1;          // Initial untimed warm-up passes (0 .. 5)
    uint32_t            seed          = 42;         // Deterministic pseudo-random seed
    std::vector<int>    worker_counts = {1, 2, 4};  // Parallel thread pool counts to test
};

// Single generated thermal simulation case
struct BenchmarkCase {
    int                                      case_id = 0;
    workbench::thermal_fem::ThermalParameters params;
};

// Summary metrics extracted from a solved thermal case
struct CaseSummary {
    int                 case_id                = 0;
    double              max_temperature_C      = 0.0;
    double              midpoint_temperature_C = 0.0;
    double              max_error_C            = 0.0;
    std::vector<double> nodal_temperatures;
};

// Timing metrics and speedup statistics for an execution mode
struct TimingResult {
    int                 worker_count   = 0;     // 0 = Serial baseline, >= 1 = Parallel workers
    std::vector<double> raw_times_ms;           // Measured execution time per repetition [ms]
    double              median_time_ms = 0.0;   // Median execution time [ms]
    double              min_time_ms    = 0.0;   // Minimum execution time [ms]
    double              max_time_ms    = 0.0;   // Maximum execution time [ms]
    double              speedup        = 1.0;   // Speedup S = T_serial_median / T_par_median
    double              efficiency     = 1.0;   // Parallel efficiency E = S / worker_count
};

// Numerical correctness verification comparing serial and parallel results
struct VerificationResult {
    bool        passed                     = false;
    int         cases_checked              = 0;
    double      max_temperature_diff_C     = 0.0;   // Maximum abs diff across all nodes & cases [°C]
    std::string error_message;
};

// Host system hardware and build environment metadata
struct SystemInfo {
    int         hardware_concurrency = 0;
    std::string compiler;
    std::string cpp_standard;
    std::string os;
    std::string build_mode;
};

// Complete benchmark execution output
struct BenchmarkResult {
    bool                      success = false;
    std::string               error_message;
    BenchmarkConfig           config;
    SystemInfo                system_info;
    TimingResult              serial_timing;
    std::vector<TimingResult> parallel_timings;
    VerificationResult        verification;
    std::vector<CaseSummary>  sample_cases;     // First few cases for verification inspection
};

// Validates configuration parameters; returns empty string if valid, error message otherwise
std::string validate_benchmark_config(const BenchmarkConfig& config);

// Detects host CPU hardware concurrency and environment metadata
SystemInfo get_system_info();

// Generates a deterministic collection of valid independent thermal cases
std::vector<BenchmarkCase> generate_benchmark_cases(const BenchmarkConfig& config);

// Executes cases sequentially in a single thread
std::vector<CaseSummary> run_serial_batch(const std::vector<BenchmarkCase>& cases, int elements);

// Executes cases concurrently using a bounded pool of worker threads
std::vector<CaseSummary> run_parallel_batch(const std::vector<BenchmarkCase>& cases, int elements, int num_workers);

// Verifies numerical agreement between serial and parallel solutions (<= 1e-8 °C)
bool verify_case_results(const std::vector<CaseSummary>& serial_res,
                         const std::vector<CaseSummary>& par_res,
                         VerificationResult& out_verification);

// Runs complete benchmark harness (warm-up, repetitions, timings, and verification)
BenchmarkResult execute_benchmark(const BenchmarkConfig& config);

// Parses JSON input request into BenchmarkConfig
bool parse_benchmark_json(const std::string& json_str, BenchmarkConfig& out_config, std::string& out_error);

// Serializes BenchmarkResult into formatted JSON string for REST API delivery
std::string benchmark_result_to_json(const BenchmarkResult& result);

} // namespace benchmark
} // namespace workbench

#endif // WORKBENCH_PARALLEL_BENCHMARK_HPP
