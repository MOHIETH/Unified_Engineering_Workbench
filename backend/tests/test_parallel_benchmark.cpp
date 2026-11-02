// ============================================================================
// Unified Engineering Workbench - Parallel Benchmark Unit Tests
//
// Purpose: Validates CPU multicore thermal simulation benchmarking:
//          - Deterministic case generation with fixed seed
//          - Thread pool execution correctness (serial vs parallel)
//          - Strict numerical equivalence (difference <= 1e-8 °C)
//          - Dynamic work dispatch and deterministic result ordering
//          - Timing statistics calculation (median, speedup, efficiency)
//          - Parameter and worker configuration validation
//          - System information detection
//          - JSON configuration parsing and serialization
// ============================================================================

#include "parallel_benchmark.hpp"

#include <iostream>
#include <cassert>
#include <cmath>
#include <string>
#include <vector>

using namespace workbench::benchmark;

// 1. Case generation reproducibility with fixed seed
void test_case_generation_reproducibility() {
    BenchmarkConfig cfg1;
    cfg1.cases = 50;
    cfg1.seed = 42;

    BenchmarkConfig cfg2;
    cfg2.cases = 50;
    cfg2.seed = 42;

    BenchmarkConfig cfg_diff;
    cfg_diff.cases = 50;
    cfg_diff.seed = 999;

    auto cases1 = generate_benchmark_cases(cfg1);
    auto cases2 = generate_benchmark_cases(cfg2);
    auto cases_diff = generate_benchmark_cases(cfg_diff);

    assert(cases1.size() == 50);
    assert(cases2.size() == 50);
    assert(cases_diff.size() == 50);

    for (size_t i = 0; i < cases1.size(); ++i) {
        assert(cases1[i].case_id == cases2[i].case_id);
        assert(cases1[i].params.conductivity == cases2[i].params.conductivity);
        assert(cases1[i].params.heat_generation == cases2[i].params.heat_generation);
        assert(cases1[i].params.t_left == cases2[i].params.t_left);
        assert(cases1[i].params.t_right == cases2[i].params.t_right);
    }

    // Different seed should produce different parameters
    bool found_difference = false;
    for (size_t i = 0; i < cases1.size(); ++i) {
        if (cases1[i].params.conductivity != cases_diff[i].params.conductivity ||
            cases1[i].params.heat_generation != cases_diff[i].params.heat_generation) {
            found_difference = true;
            break;
        }
    }
    assert(found_difference);

    std::cout << "  [PASS] Test 1: Fixed-seed case generation is strictly reproducible.\n";
}

// 2. Physical parameters validity of generated cases
void test_case_physical_parameters_validity() {
    BenchmarkConfig cfg;
    cfg.cases = 100;
    cfg.seed = 12345;

    auto cases = generate_benchmark_cases(cfg);

    for (const auto& c : cases) {
        assert(c.case_id >= 1);
        assert(c.params.conductivity >= 2.0 && c.params.conductivity <= 40.0);
        assert(c.params.heat_generation >= 2000.0 && c.params.heat_generation <= 40000.0);
        assert(c.params.length == 1.0);
        assert(c.params.area == 1.0e-4);
        assert(c.params.t_left == 100.0);
        assert(c.params.t_right == 20.0);
    }

    std::cout << "  [PASS] Test 2: Generated case parameters satisfy physical ranges.\n";
}

// 3. Serial batch execution
void test_serial_batch_execution() {
    BenchmarkConfig cfg;
    cfg.cases = 15;
    cfg.seed = 42;
    cfg.elements = 30;

    auto cases = generate_benchmark_cases(cfg);
    auto results = run_serial_batch(cases, cfg.elements);

    assert(results.size() == 15);
    for (size_t i = 0; i < results.size(); ++i) {
        assert(results[i].case_id == static_cast<int>(i + 1));
        assert(results[i].nodal_temperatures.size() == 31);
        assert(results[i].max_temperature_C > 0.0);
    }

    std::cout << "  [PASS] Test 3: Serial batch execution solves all cases successfully.\n";
}

// 4. Parallel execution with 1 worker
void test_parallel_1_worker_execution() {
    BenchmarkConfig cfg;
    cfg.cases = 15;
    cfg.seed = 42;
    cfg.elements = 30;

    auto cases = generate_benchmark_cases(cfg);
    auto results = run_parallel_batch(cases, cfg.elements, 1);

    assert(results.size() == 15);
    for (size_t i = 0; i < results.size(); ++i) {
        assert(results[i].case_id == static_cast<int>(i + 1));
        assert(results[i].nodal_temperatures.size() == 31);
    }

    std::cout << "  [PASS] Test 4: Parallel execution with 1 worker completes successfully.\n";
}

// 5. Parallel execution with multiple workers (2 and 4 workers)
void test_parallel_multi_worker_execution() {
    BenchmarkConfig cfg;
    cfg.cases = 20;
    cfg.seed = 42;
    cfg.elements = 25;

    auto cases = generate_benchmark_cases(cfg);
    int hw = get_system_info().hardware_concurrency;
    int w2 = (hw >= 2) ? 2 : 1;
    int w4 = (hw >= 4) ? 4 : (hw >= 2 ? 2 : 1);

    auto res2 = run_parallel_batch(cases, cfg.elements, w2);
    assert(res2.size() == 20);
    for (const auto& r : res2) {
        assert(r.nodal_temperatures.size() == 26);
    }

    auto res4 = run_parallel_batch(cases, cfg.elements, w4);
    assert(res4.size() == 20);
    for (const auto& r : res4) {
        assert(r.nodal_temperatures.size() == 26);
    }

    std::cout << "  [PASS] Test 5: Parallel execution with multiple workers completes cleanly.\n";
}

// 6. Deterministic ordering: result[i] corresponds to case[i]
void test_deterministic_ordering() {
    BenchmarkConfig cfg;
    cfg.cases = 25;
    cfg.seed = 777;
    cfg.elements = 20;

    auto cases = generate_benchmark_cases(cfg);
    int hw = get_system_info().hardware_concurrency;
    int workers = (hw >= 4) ? 4 : (hw >= 2 ? 2 : 1);

    auto serial_res = run_serial_batch(cases, cfg.elements);
    auto par_res = run_parallel_batch(cases, cfg.elements, workers);

    assert(serial_res.size() == 25);
    assert(par_res.size() == 25);

    for (size_t i = 0; i < 25; ++i) {
        assert(serial_res[i].case_id == static_cast<int>(i + 1));
        assert(par_res[i].case_id == static_cast<int>(i + 1));
        assert(std::abs(serial_res[i].max_temperature_C - par_res[i].max_temperature_C) < 1.0e-10);
    }

    std::cout << "  [PASS] Test 6: Dynamic dispatch guarantees exact deterministic result ordering.\n";
}

// 7. Strict serial vs parallel numerical agreement (<= 1e-8 °C)
void test_serial_vs_parallel_numerical_agreement() {
    BenchmarkConfig cfg;
    cfg.cases = 30;
    cfg.seed = 101;
    cfg.elements = 40;

    auto cases = generate_benchmark_cases(cfg);
    int hw = get_system_info().hardware_concurrency;
    int workers = (hw >= 4) ? 4 : (hw >= 2 ? 2 : 1);

    auto serial_res = run_serial_batch(cases, cfg.elements);
    auto par_res = run_parallel_batch(cases, cfg.elements, workers);

    VerificationResult ver;
    bool verified = verify_case_results(serial_res, par_res, ver);

    assert(verified);
    assert(ver.passed);
    assert(ver.cases_checked == 30);
    assert(ver.max_temperature_diff_C <= 1.0e-8);

    std::cout << "  [PASS] Test 7: Serial vs parallel solutions match to <= 1e-8 °C across all nodes.\n";
}

// 8. Verification metrics and error injection detection
void test_verification_error_injection() {
    BenchmarkConfig cfg;
    cfg.cases = 10;
    cfg.seed = 42;
    cfg.elements = 20;

    auto cases = generate_benchmark_cases(cfg);
    auto serial_res = run_serial_batch(cases, cfg.elements);
    auto modified_res = serial_res;

    // Inject artificial numerical deviation in case 3 node 10
    modified_res[3].nodal_temperatures[10] += 1.0e-4; // 0.0001 °C deviation > 1e-8

    VerificationResult ver;
    bool verified = verify_case_results(serial_res, modified_res, ver);

    assert(!verified);
    assert(!ver.passed);
    assert(ver.max_temperature_diff_C >= 1.0e-5);

    std::cout << "  [PASS] Test 8: Verification correctly catches numerical discrepancies > 1e-8 °C.\n";
}

// 9. Worker count and parameter bounds validation
void test_parameter_and_worker_validation() {
    BenchmarkConfig cfg;
    assert(validate_benchmark_config(cfg).empty());

    // Invalid case count
    cfg.cases = 0;
    assert(!validate_benchmark_config(cfg).empty());
    cfg.cases = 5000;
    assert(!validate_benchmark_config(cfg).empty());
    cfg.cases = 100;

    // Invalid mesh elements
    cfg.elements = 2;
    assert(!validate_benchmark_config(cfg).empty());
    cfg.elements = 2000;
    assert(!validate_benchmark_config(cfg).empty());
    cfg.elements = 40;

    // Invalid repetitions
    cfg.repetitions = 0;
    assert(!validate_benchmark_config(cfg).empty());
    cfg.repetitions = 5;

    // Invalid worker count values
    cfg.worker_counts = {0, 2};
    assert(!validate_benchmark_config(cfg).empty());

    cfg.worker_counts = {1, 9999};
    assert(!validate_benchmark_config(cfg).empty());

    std::cout << "  [PASS] Test 9: Configuration and worker bounds validation properly rejects invalid inputs.\n";
}

// 10. System info detection
void test_system_info_detection() {
    auto sys = get_system_info();

    assert(sys.hardware_concurrency > 0);
    assert(!sys.compiler.empty());
    assert(!sys.os.empty());
    assert(!sys.build_mode.empty());

    std::cout << "  [PASS] Test 10: System info correctly detected (" 
              << sys.hardware_concurrency << " hardware threads, " << sys.compiler << ").\n";
}

// 11. JSON parsing robustness
void test_json_parsing() {
    BenchmarkConfig cfg;
    std::string err;

    // Valid full JSON
    std::string valid_json = "{"
        "\"cases\": 50,"
        "\"elements\": 30,"
        "\"repetitions\": 3,"
        "\"warmup_runs\": 1,"
        "\"seed\": 1234,"
        "\"worker_counts\": [1, 2, 4]"
    "}";
    assert(parse_benchmark_json(valid_json, cfg, err));
    assert(cfg.cases == 50);
    assert(cfg.elements == 30);
    assert(cfg.repetitions == 3);
    assert(cfg.warmup_runs == 1);
    assert(cfg.seed == 1234);
    assert(cfg.worker_counts.size() == 3);
    assert(cfg.worker_counts[0] == 1);
    assert(cfg.worker_counts[1] == 2);
    assert(cfg.worker_counts[2] == 4);

    // Also supports synonym names (case_count and mesh_elements)
    BenchmarkConfig syn_cfg;
    std::string syn_json = "{\"case_count\": 80, \"mesh_elements\": 25}";
    assert(parse_benchmark_json(syn_json, syn_cfg, err));
    assert(syn_cfg.cases == 80);
    assert(syn_cfg.elements == 25);

    // Empty body should keep defaults
    BenchmarkConfig def_cfg;
    BenchmarkConfig parsed_def;
    assert(parse_benchmark_json("{}", parsed_def, err));
    assert(parsed_def.cases == def_cfg.cases);
    assert(parsed_def.elements == def_cfg.elements);

    // Malformed JSON should be rejected
    BenchmarkConfig bad_cfg;
    assert(!parse_benchmark_json("{cases: 50}", bad_cfg, err));
    assert(!err.empty());

    std::cout << "  [PASS] Test 11: JSON configuration parsing succeeds and handles edge cases.\n";
}

// 12. Full benchmark execution and JSON serialization
void test_full_benchmark_execution_and_serialization() {
    BenchmarkConfig cfg;
    cfg.cases = 10;
    cfg.elements = 20;
    cfg.repetitions = 2;
    cfg.warmup_runs = 1;
    cfg.seed = 42;
    cfg.worker_counts = {1, 2};

    auto res = execute_benchmark(cfg);

    assert(res.success);
    assert(res.serial_timing.raw_times_ms.size() == 2);
    assert(res.serial_timing.median_time_ms > 0.0);
    assert(res.parallel_timings.size() == 2);
    assert(res.parallel_timings[0].worker_count == 1);
    assert(res.parallel_timings[1].worker_count == 2);
    assert(res.verification.passed);
    assert(res.verification.max_temperature_diff_C <= 1.0e-8);

    std::string json = benchmark_result_to_json(res);
    assert(!json.empty());
    assert(json.find("\"status\": \"ok\"") != std::string::npos);
    assert(json.find("\"serial_timing\"") != std::string::npos);
    assert(json.find("\"parallel_timings\"") != std::string::npos);
    assert(json.find("\"verification\"") != std::string::npos);
    assert(json.find("\"system_info\"") != std::string::npos);

    std::cout << "  [PASS] Test 12: Full benchmark execution and JSON serialization succeed.\n";
}

int main() {
    std::cout << "\n=======================================================\n";
    std::cout << "Running Unified Engineering Workbench Parallel Benchmark Tests\n";
    std::cout << "=======================================================\n\n";

    test_case_generation_reproducibility();
    test_case_physical_parameters_validity();
    test_serial_batch_execution();
    test_parallel_1_worker_execution();
    test_parallel_multi_worker_execution();
    test_deterministic_ordering();
    test_serial_vs_parallel_numerical_agreement();
    test_verification_error_injection();
    test_parameter_and_worker_validation();
    test_system_info_detection();
    test_json_parsing();
    test_full_benchmark_execution_and_serialization();

    std::cout << "\n=======================================================\n";
    std::cout << "All 12 Parallel Benchmark Unit Tests Passed Successfully!\n";
    std::cout << "=======================================================\n\n";

    return 0;
}
