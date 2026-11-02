// ============================================================================
// Unified Engineering Workbench - Multicore Performance Benchmark Implementation
//
// Purpose: Implements serial and multicore parallel execution of independent
//          1D thermal FEM simulations with fair timing, median calculation,
//          speedup/efficiency metrics, and numerical correctness verification.
// ============================================================================

#include "parallel_benchmark.hpp"

#include <chrono>
#include <thread>
#include <atomic>
#include <mutex>
#include <random>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <stdexcept>
#include <cctype>

namespace workbench {
namespace benchmark {

namespace {

// Helper: Trim leading and trailing whitespace
std::string trim_str(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

// Helper: Safely parse integer from string
bool parse_int(const std::string& str, int& out) {
    if (str.empty()) return false;
    char* endptr = nullptr;
    long v = std::strtol(str.c_str(), &endptr, 10);
    if (endptr == str.c_str() || *endptr != '\0') return false;
    out = static_cast<int>(v);
    return true;
}

// Helper: Safely parse unsigned int from string
bool parse_uint32(const std::string& str, uint32_t& out) {
    if (str.empty()) return false;
    char* endptr = nullptr;
    unsigned long v = std::strtoul(str.c_str(), &endptr, 10);
    if (endptr == str.c_str() || *endptr != '\0') return false;
    out = static_cast<uint32_t>(v);
    return true;
}

// Helper: Computes min, max, and median from raw timing repetitions
void compute_timing_statistics(TimingResult& tr) {
    if (tr.raw_times_ms.empty()) {
        tr.min_time_ms = 0.0;
        tr.max_time_ms = 0.0;
        tr.median_time_ms = 0.0;
        return;
    }

    std::vector<double> sorted = tr.raw_times_ms;
    std::sort(sorted.begin(), sorted.end());

    tr.min_time_ms = sorted.front();
    tr.max_time_ms = sorted.back();

    size_t n = sorted.size();
    if (n % 2 == 1) {
        tr.median_time_ms = sorted[n / 2];
    } else {
        tr.median_time_ms = 0.5 * (sorted[n / 2 - 1] + sorted[n / 2]);
    }
}

// Extracts summary metrics from a solved FEM solution
CaseSummary extract_case_summary(int case_id, const workbench::thermal_fem::MeshSolution& sol) {
    CaseSummary summary;
    summary.case_id = case_id;
    summary.max_error_C = sol.max_absolute_error_C;

    double max_t = -1.0e30;
    summary.nodal_temperatures.reserve(sol.nodes.size());
    for (const auto& node : sol.nodes) {
        summary.nodal_temperatures.push_back(node.t_fem);
        if (node.t_fem > max_t) {
            max_t = node.t_fem;
        }
    }
    summary.max_temperature_C = (max_t > -1.0e29) ? max_t : 0.0;

    if (!sol.midpoints.empty()) {
        summary.midpoint_temperature_C = sol.midpoints[sol.midpoints.size() / 2].t_fem;
    }
    return summary;
}

} // anonymous namespace

// ============================================================================
// System Information Detection
// ============================================================================
SystemInfo get_system_info() {
    SystemInfo info;
    unsigned int hc = std::thread::hardware_concurrency();
    info.hardware_concurrency = (hc > 0) ? static_cast<int>(hc) : 1;

#if defined(__GNUC__)
    info.compiler = "GCC " + std::to_string(__GNUC__) + "." +
                    std::to_string(__GNUC_MINOR__) + "." +
                    std::to_string(__GNUC_PATCHLEVEL__);
#elif defined(_MSC_VER)
    info.compiler = "MSVC " + std::to_string(_MSC_VER);
#elif defined(__clang__)
    info.compiler = "Clang " + std::to_string(__clang_major__) + "." +
                    std::to_string(__clang_minor__);
#else
    info.compiler = "Standard C++ Compiler";
#endif

    info.cpp_standard = "C++" + std::to_string(__cplusplus);

#if defined(_WIN32) || defined(_WIN64)
    info.os = "Windows x64";
#elif defined(__linux__)
    info.os = "Linux";
#elif defined(__APPLE__)
    info.os = "macOS";
#else
    info.os = "Generic OS";
#endif

#if defined(NDEBUG)
    info.build_mode = "Release (-O3/-O2)";
#else
    info.build_mode = "Debug";
#endif

    return info;
}

// ============================================================================
// Parameter Validation
// ============================================================================
std::string validate_benchmark_config(const BenchmarkConfig& config) {
    if (config.cases < 1 || config.cases > 2000) {
        return "Invalid case count: must be between 1 and 2000 cases (got " +
               std::to_string(config.cases) + ").";
    }
    if (config.elements < 5 || config.elements > 500) {
        return "Invalid mesh elements: must be between 5 and 500 elements (got " +
               std::to_string(config.elements) + ").";
    }
    if (config.repetitions < 1 || config.repetitions > 20) {
        return "Invalid repetitions: must be between 1 and 20 timed runs (got " +
               std::to_string(config.repetitions) + ").";
    }
    if (config.warmup_runs < 0 || config.warmup_runs > 5) {
        return "Invalid warm-up runs: must be between 0 and 5 runs (got " +
               std::to_string(config.warmup_runs) + ").";
    }

    int max_hw = get_system_info().hardware_concurrency;
    for (int wc : config.worker_counts) {
        if (wc < 1) {
            return "Invalid worker count: workers must be >= 1 (got " + std::to_string(wc) + ").";
        }
        if (wc > max_hw) {
            return "Invalid worker count: worker count " + std::to_string(wc) +
                   " exceeds available CPU hardware concurrency (" + std::to_string(max_hw) + ").";
        }
    }
    return "";
}

// ============================================================================
// Benchmark Case Generation
// ============================================================================
std::vector<BenchmarkCase> generate_benchmark_cases(const BenchmarkConfig& config) {
    std::vector<BenchmarkCase> cases;
    cases.reserve(config.cases);

    // Deterministic pseudo-random number generator
    std::mt19937 gen(config.seed);

    // Physically realistic variation ranges:
    // Thermal conductivity: 2.0 to 40.0 W/(m·K) (covering typical metals & alloys)
    // Volumetric heat generation: 2,000 to 40,000 W/m³
    std::uniform_real_distribution<double> dist_k(2.0, 40.0);
    std::uniform_real_distribution<double> dist_q(2000.0, 40000.0);

    for (int i = 0; i < config.cases; ++i) {
        BenchmarkCase bc;
        bc.case_id = i + 1;

        bc.params.length          = 1.0;
        bc.params.area            = 1.0e-4;
        bc.params.conductivity    = dist_k(gen);
        bc.params.heat_generation = dist_q(gen);
        bc.params.t_left          = 100.0;
        bc.params.t_right         = 20.0;
        bc.params.elements        = config.elements;

        cases.push_back(bc);
    }
    return cases;
}

// ============================================================================
// Serial Batch Execution
// ============================================================================
std::vector<CaseSummary> run_serial_batch(const std::vector<BenchmarkCase>& cases, int elements) {
    std::vector<CaseSummary> results;
    results.reserve(cases.size());

    for (const auto& c : cases) {
        auto sol = workbench::thermal_fem::solve_1d_fem(c.params, elements);
        results.push_back(extract_case_summary(c.case_id, sol));
    }
    return results;
}

// ============================================================================
// CPU-Parallel Batch Execution
// ============================================================================
std::vector<CaseSummary> run_parallel_batch(const std::vector<BenchmarkCase>& cases, int elements, int num_workers) {
    int max_hw = get_system_info().hardware_concurrency;
    int actual_workers = std::min(std::max(num_workers, 1), max_hw);

    std::vector<CaseSummary> results(cases.size());
    std::atomic<size_t> next_case_idx{0};
    std::atomic<bool> worker_failed{false};
    std::string failure_message;
    std::mutex err_mutex;

    std::vector<std::thread> workers;
    workers.reserve(actual_workers);

    for (int w = 0; w < actual_workers; ++w) {
        workers.emplace_back([&]() {
            try {
                while (true) {
                    if (worker_failed.load()) {
                        break;
                    }

                    size_t idx = next_case_idx.fetch_add(1);
                    if (idx >= cases.size()) {
                        break;
                    }

                    const auto& c = cases[idx];
                    auto sol = workbench::thermal_fem::solve_1d_fem(c.params, elements);
                    results[idx] = extract_case_summary(c.case_id, sol);
                }
            } catch (const std::exception& ex) {
                worker_failed.store(true);
                std::lock_guard<std::mutex> lock(err_mutex);
                failure_message = ex.what();
            }
        });
    }

    // Cleanly join all worker threads
    for (auto& t : workers) {
        if (t.joinable()) {
            t.join();
        }
    }

    if (worker_failed.load()) {
        throw std::runtime_error("Parallel worker failed: " + failure_message);
    }

    return results;
}

// ============================================================================
// Correctness Verification
// ============================================================================
bool verify_case_results(const std::vector<CaseSummary>& serial_res,
                         const std::vector<CaseSummary>& par_res,
                         VerificationResult& out_verification) {
    out_verification.cases_checked = static_cast<int>(serial_res.size());
    out_verification.max_temperature_diff_C = 0.0;
    out_verification.passed = false;
    out_verification.error_message.clear();

    if (serial_res.size() != par_res.size()) {
        out_verification.error_message = "Mismatched result count: serial=" +
            std::to_string(serial_res.size()) + ", parallel=" + std::to_string(par_res.size());
        return false;
    }

    const double TOLERANCE_C = 1.0e-8;
    double max_diff = 0.0;

    for (size_t i = 0; i < serial_res.size(); ++i) {
        const auto& s = serial_res[i];
        const auto& p = par_res[i];

        if (s.case_id != p.case_id) {
            out_verification.error_message = "Ordering mismatch at index " + std::to_string(i) +
                ": serial case_id=" + std::to_string(s.case_id) +
                ", parallel case_id=" + std::to_string(p.case_id);
            return false;
        }

        if (s.nodal_temperatures.size() != p.nodal_temperatures.size()) {
            out_verification.error_message = "Nodal temperature array size mismatch for case " +
                std::to_string(s.case_id);
            return false;
        }

        for (size_t j = 0; j < s.nodal_temperatures.size(); ++j) {
            double diff = std::abs(s.nodal_temperatures[j] - p.nodal_temperatures[j]);
            if (diff > max_diff) {
                max_diff = diff;
            }
        }
    }

    out_verification.max_temperature_diff_C = max_diff;
    if (max_diff <= TOLERANCE_C) {
        out_verification.passed = true;
        return true;
    } else {
        out_verification.passed = false;
        out_verification.error_message = "Maximum temperature difference (" +
            std::to_string(max_diff) + " °C) exceeds strict tolerance limit (" +
            std::to_string(TOLERANCE_C) + " °C).";
        return false;
    }
}

// ============================================================================
// Full Benchmark Execution Pipeline
// ============================================================================
BenchmarkResult execute_benchmark(const BenchmarkConfig& config) {
    BenchmarkResult result;
    result.config = config;
    result.system_info = get_system_info();

    std::string val_err = validate_benchmark_config(config);
    if (!val_err.empty()) {
        result.success = false;
        result.error_message = val_err;
        return result;
    }

    try {
        // 1. Generate identical benchmark cases for all runs
        auto cases = generate_benchmark_cases(config);

        // Sanitize and deduplicate worker counts
        std::vector<int> active_workers;
        int max_hw = result.system_info.hardware_concurrency;
        for (int wc : config.worker_counts) {
            int clamped = std::min(std::max(wc, 1), max_hw);
            if (std::find(active_workers.begin(), active_workers.end(), clamped) == active_workers.end()) {
                active_workers.push_back(clamped);
            }
        }
        std::sort(active_workers.begin(), active_workers.end());

        // 2. Perform untimed warm-up passes to stabilize CPU caches & clocks
        for (int w = 0; w < config.warmup_runs; ++w) {
            run_serial_batch(cases, config.elements);
            for (int wc : active_workers) {
                run_parallel_batch(cases, config.elements, wc);
            }
        }

        // 3. Timed Serial Execution Repetitions
        result.serial_timing.worker_count = 0;
        result.serial_timing.raw_times_ms.reserve(config.repetitions);
        std::vector<CaseSummary> last_serial_results;

        for (int r = 0; r < config.repetitions; ++r) {
            auto t0 = std::chrono::steady_clock::now();
            last_serial_results = run_serial_batch(cases, config.elements);
            auto t1 = std::chrono::steady_clock::now();

            double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
            result.serial_timing.raw_times_ms.push_back(ms);
        }
        compute_timing_statistics(result.serial_timing);
        result.serial_timing.speedup = 1.0;
        result.serial_timing.efficiency = 1.0;

        // 4. Timed Parallel Execution Repetitions
        result.parallel_timings.reserve(active_workers.size());
        double overall_max_diff = 0.0;
        bool all_validations_passed = true;

        for (int wc : active_workers) {
            TimingResult par_tr;
            par_tr.worker_count = wc;
            par_tr.raw_times_ms.reserve(config.repetitions);
            std::vector<CaseSummary> last_par_results;

            for (int r = 0; r < config.repetitions; ++r) {
                auto t0 = std::chrono::steady_clock::now();
                last_par_results = run_parallel_batch(cases, config.elements, wc);
                auto t1 = std::chrono::steady_clock::now();

                double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
                par_tr.raw_times_ms.push_back(ms);
            }
            compute_timing_statistics(par_tr);

            // Calculate speedup and efficiency relative to serial baseline
            if (par_tr.median_time_ms > 1.0e-9) {
                par_tr.speedup = result.serial_timing.median_time_ms / par_tr.median_time_ms;
                par_tr.efficiency = par_tr.speedup / static_cast<double>(wc);
            } else {
                par_tr.speedup = 1.0;
                par_tr.efficiency = 1.0;
            }

            result.parallel_timings.push_back(par_tr);

            // Correctness check against serial results
            VerificationResult ver;
            if (!verify_case_results(last_serial_results, last_par_results, ver)) {
                all_validations_passed = false;
                result.verification = ver;
            }
            if (ver.max_temperature_diff_C > overall_max_diff) {
                overall_max_diff = ver.max_temperature_diff_C;
            }
        }

        result.verification.passed = all_validations_passed;
        result.verification.cases_checked = static_cast<int>(cases.size());
        result.verification.max_temperature_diff_C = overall_max_diff;

        if (!all_validations_passed) {
            result.success = false;
            result.error_message = "Correctness verification failed: " + result.verification.error_message;
            return result;
        }

        // Store sample cases (first 5 cases) for inspection
        size_t sample_count = std::min(cases.size(), static_cast<size_t>(5));
        result.sample_cases.assign(last_serial_results.begin(), last_serial_results.begin() + sample_count);

        result.success = true;
    } catch (const std::exception& ex) {
        result.success = false;
        result.error_message = "Benchmark execution failure: " + std::string(ex.what());
    }

    return result;
}

// ============================================================================
// JSON Parser for Benchmark Request
// ============================================================================
bool parse_benchmark_json(const std::string& json_str, BenchmarkConfig& out_config, std::string& out_error) {
    out_config = BenchmarkConfig();

    std::string s = trim_str(json_str);
    if (s.empty() || s == "{}") {
        return true; // use defaults
    }

    if (s.front() != '{' || s.back() != '}') {
        out_error = "Malformed JSON: body must be enclosed in '{ ... }'.";
        return false;
    }

    std::string content = s.substr(1, s.size() - 2);
    size_t i = 0;

    while (i < content.size()) {
        while (i < content.size() && (std::isspace(static_cast<unsigned char>(content[i])) || content[i] == ',')) {
            ++i;
        }
        if (i >= content.size()) break;

        if (content[i] != '"') {
            out_error = "Malformed JSON: expected key in quotes.";
            return false;
        }

        size_t key_start = i + 1;
        size_t key_end = content.find('"', key_start);
        if (key_end == std::string::npos) {
            out_error = "Malformed JSON: unterminated key quote.";
            return false;
        }
        std::string key = content.substr(key_start, key_end - key_start);
        i = key_end + 1;

        while (i < content.size() && std::isspace(static_cast<unsigned char>(content[i]))) ++i;
        if (i >= content.size() || content[i] != ':') {
            out_error = "Malformed JSON: expected ':' after key '" + key + "'.";
            return false;
        }
        ++i; // skip ':'

        while (i < content.size() && std::isspace(static_cast<unsigned char>(content[i]))) ++i;
        if (i >= content.size()) {
            out_error = "Malformed JSON: missing value for key '" + key + "'.";
            return false;
        }

        // Value parsing
        if (key == "worker_counts") {
            // Parse array of integers [1, 2, 4]
            if (content[i] != '[') {
                out_error = "Invalid value for 'worker_counts': expected JSON array '[ ... ]'.";
                return false;
            }
            size_t arr_end = content.find(']', i);
            if (arr_end == std::string::npos) {
                out_error = "Malformed JSON: unterminated array in 'worker_counts'.";
                return false;
            }
            std::string arr_str = content.substr(i + 1, arr_end - i - 1);
            i = arr_end + 1;

            out_config.worker_counts.clear();
            std::stringstream ss(arr_str);
            std::string item;
            while (std::getline(ss, item, ',')) {
                std::string t_item = trim_str(item);
                if (!t_item.empty()) {
                    int val = 0;
                    if (!parse_int(t_item, val) || val < 1) {
                        out_error = "Invalid worker count in array: expected positive integer, got '" + t_item + "'.";
                        return false;
                    }
                    out_config.worker_counts.push_back(val);
                }
            }
            if (out_config.worker_counts.empty()) {
                out_config.worker_counts = {1, 2, 4};
            }
        } else {
            size_t val_start = i;
            while (i < content.size() && content[i] != ',' && content[i] != '}') {
                ++i;
            }
            std::string val_str = trim_str(content.substr(val_start, i - val_start));

            int int_val = 0;
            uint32_t uint_val = 0;

            if (key == "cases" || key == "case_count") {
                if (!parse_int(val_str, int_val)) {
                    out_error = "Invalid value for 'cases': expected positive integer, got '" + val_str + "'.";
                    return false;
                }
                out_config.cases = int_val;
            } else if (key == "elements" || key == "mesh_elements") {
                if (!parse_int(val_str, int_val)) {
                    out_error = "Invalid value for 'elements': expected positive integer, got '" + val_str + "'.";
                    return false;
                }
                out_config.elements = int_val;
            } else if (key == "repetitions") {
                if (!parse_int(val_str, int_val)) {
                    out_error = "Invalid value for 'repetitions': expected positive integer, got '" + val_str + "'.";
                    return false;
                }
                out_config.repetitions = int_val;
            } else if (key == "warmup_runs") {
                if (!parse_int(val_str, int_val)) {
                    out_error = "Invalid value for 'warmup_runs': expected non-negative integer, got '" + val_str + "'.";
                    return false;
                }
                out_config.warmup_runs = int_val;
            } else if (key == "seed") {
                if (!parse_uint32(val_str, uint_val)) {
                    out_error = "Invalid value for 'seed': expected unsigned integer, got '" + val_str + "'.";
                    return false;
                }
                out_config.seed = uint_val;
            }
        }
    }

    return true;
}

// ============================================================================
// Serialize Benchmark Result to JSON
// ============================================================================
std::string benchmark_result_to_json(const BenchmarkResult& res) {
    if (!res.success) {
        std::ostringstream err_json;
        err_json << "{\n";
        err_json << "  \"status\": \"error\",\n";
        err_json << "  \"error\": \"";
        for (char c : res.error_message) {
            if (c == '"') err_json << "\\\"";
            else if (c == '\\') err_json << "\\\\";
            else if (c == '\n') err_json << "\\n";
            else if (c == '\r') err_json << "\\r";
            else err_json << c;
        }
        err_json << "\"\n";
        err_json << "}\n";
        return err_json.str();
    }

    std::ostringstream json;
    json << std::fixed << std::setprecision(4);

    json << "{\n";
    json << "  \"status\": \"ok\",\n";
    json << "  \"service\": \"Multicore Thermal FEM Benchmark\",\n";

    // Configuration block
    json << "  \"configuration\": {\n";
    json << "    \"cases\": " << res.config.cases << ",\n";
    json << "    \"elements\": " << res.config.elements << ",\n";
    json << "    \"repetitions\": " << res.config.repetitions << ",\n";
    json << "    \"warmup_runs\": " << res.config.warmup_runs << ",\n";
    json << "    \"seed\": " << res.config.seed << ",\n";
    json << "    \"worker_counts\": [";
    for (size_t i = 0; i < res.config.worker_counts.size(); ++i) {
        json << res.config.worker_counts[i];
        if (i + 1 < res.config.worker_counts.size()) json << ", ";
    }
    json << "]\n";
    json << "  },\n";

    // System Info block
    json << "  \"system_info\": {\n";
    json << "    \"hardware_concurrency\": " << res.system_info.hardware_concurrency << ",\n";
    json << "    \"compiler\": \"" << res.system_info.compiler << "\",\n";
    json << "    \"cpp_standard\": \"" << res.system_info.cpp_standard << "\",\n";
    json << "    \"os\": \"" << res.system_info.os << "\",\n";
    json << "    \"build_mode\": \"" << res.system_info.build_mode << "\"\n";
    json << "  },\n";

    // Serial Timing block
    json << "  \"serial_timing\": {\n";
    json << "    \"worker_count\": 0,\n";
    json << "    \"median_ms\": " << res.serial_timing.median_time_ms << ",\n";
    json << "    \"median_time_ms\": " << res.serial_timing.median_time_ms << ",\n";
    json << "    \"min_ms\": " << res.serial_timing.min_time_ms << ",\n";
    json << "    \"min_time_ms\": " << res.serial_timing.min_time_ms << ",\n";
    json << "    \"max_ms\": " << res.serial_timing.max_time_ms << ",\n";
    json << "    \"max_time_ms\": " << res.serial_timing.max_time_ms << ",\n";
    json << "    \"speedup\": 1.0,\n";
    json << "    \"efficiency\": 1.0,\n";
    json << "    \"raw_times_ms\": [";
    for (size_t i = 0; i < res.serial_timing.raw_times_ms.size(); ++i) {
        json << res.serial_timing.raw_times_ms[i];
        if (i + 1 < res.serial_timing.raw_times_ms.size()) json << ", ";
    }
    json << "]\n";
    json << "  },\n";

    // Parallel Timings array
    json << "  \"parallel_timings\": [\n";
    for (size_t i = 0; i < res.parallel_timings.size(); ++i) {
        const auto& pt = res.parallel_timings[i];
        json << "    {\n";
        json << "      \"worker_count\": " << pt.worker_count << ",\n";
        json << "      \"median_ms\": " << pt.median_time_ms << ",\n";
        json << "      \"median_time_ms\": " << pt.median_time_ms << ",\n";
        json << "      \"min_ms\": " << pt.min_time_ms << ",\n";
        json << "      \"min_time_ms\": " << pt.min_time_ms << ",\n";
        json << "      \"max_ms\": " << pt.max_time_ms << ",\n";
        json << "      \"max_time_ms\": " << pt.max_time_ms << ",\n";
        json << "      \"speedup\": " << pt.speedup << ",\n";
        json << "      \"efficiency\": " << pt.efficiency << ",\n";
        json << "      \"raw_times_ms\": [";
        for (size_t j = 0; j < pt.raw_times_ms.size(); ++j) {
            json << pt.raw_times_ms[j];
            if (j + 1 < pt.raw_times_ms.size()) json << ", ";
        }
        json << "]\n";
        json << "    }";
        if (i + 1 < res.parallel_timings.size()) json << ",";
        json << "\n";
    }
    json << "  ],\n";

    // Verification block
    json << "  \"verification\": {\n";
    json << "    \"passed\": " << (res.verification.passed ? "true" : "false") << ",\n";
    json << "    \"cases_checked\": " << res.verification.cases_checked << ",\n";
    json << "    \"max_temperature_diff_C\": " << std::scientific << std::setprecision(6)
         << res.verification.max_temperature_diff_C << ",\n";
    json << std::fixed << std::setprecision(4);
    json << "    \"tolerance_C\": 1.0e-8\n";
    json << "  },\n";

    // Sample Cases block
    json << "  \"sample_cases\": [\n";
    for (size_t i = 0; i < res.sample_cases.size(); ++i) {
        const auto& sc = res.sample_cases[i];
        json << "    {\n";
        json << "      \"case_id\": " << sc.case_id << ",\n";
        json << "      \"max_temperature_C\": " << sc.max_temperature_C << ",\n";
        json << "      \"midpoint_temperature_C\": " << sc.midpoint_temperature_C << ",\n";
        json << "      \"max_error_C\": " << sc.max_error_C << "\n";
        json << "    }";
        if (i + 1 < res.sample_cases.size()) json << ",";
        json << "\n";
    }
    json << "  ]\n";
    json << "}\n";

    return json.str();
}

} // namespace benchmark
} // namespace workbench
