// ============================================================================
// Unified Engineering Workbench - Hardware Capability Unit Tests
//
// Purpose: Validates CPU detection routines:
//          - Processor identification (vendor, brand model, architecture)
//          - Logical threads and physical cores
//          - Cache hierarchy (L1 Data, L1 Inst, L2, L3, cache line size)
//          - SIMD instruction extension detection (SSE, AVX, AVX2, FMA)
//          - JSON serialization accuracy
// ============================================================================

#include "hardware_info.hpp"

#include <iostream>
#include <cassert>
#include <string>
#include <thread>

using namespace workbench::hardware;

// 1. Detection succeeds and returns valid status
void test_detection_success() {
    auto info = detect_cpu_hardware_info();
    assert(info.detection_success);
    assert(info.error_message.empty());

    std::cout << "  [PASS] Test 1: Hardware detection succeeded.\n";
}

// 2. CPU Vendor and Model identification
void test_cpu_vendor_and_model() {
    auto info = detect_cpu_hardware_info();

    assert(!info.vendor.empty());
    assert(!info.brand_model.empty());
    assert(!info.architecture.empty());

    std::cout << "  [PASS] Test 2: CPU vendor and brand model identified ("
              << info.vendor << " | " << info.brand_model << ").\n";
}

// 3. Logical and Physical Core counts
void test_core_counts() {
    auto info = detect_cpu_hardware_info();

    unsigned int expected_concurrency = std::thread::hardware_concurrency();
    assert(info.logical_cores == static_cast<int>(expected_concurrency));
    assert(info.logical_cores > 0);
    assert(info.physical_cores > 0);
    assert(info.physical_cores <= info.logical_cores);

    std::cout << "  [PASS] Test 3: Core counts verified (Logical: "
              << info.logical_cores << ", Physical: " << info.physical_cores << ").\n";
}

// 4. Cache memory hierarchy topology
void test_cache_hierarchy() {
    auto info = detect_cpu_hardware_info();

    // Cache line size should be standard 64 bytes on modern x86/x64
    assert(info.cache_line_size == 64);

    // L1 Data cache should be at least 16 KB and a multiple of 1024
    assert(info.l1_data_cache_size >= 16 * 1024);
    assert(info.l1_data_cache_size % 1024 == 0);

    // L2 cache should be at least 128 KB
    assert(info.l2_cache_size >= 128 * 1024);

    // L3 cache should be at least 1 MB
    assert(info.l3_cache_size >= 1024 * 1024);

    std::cout << "  [PASS] Test 4: Cache hierarchy verified (Line: "
              << info.cache_line_size << "B, L1D: " << info.l1_data_cache_size / 1024
              << "KB, L2: " << info.l2_cache_size / 1024
              << "KB, L3: " << info.l3_cache_size / (1024 * 1024) << "MB).\n";
}

// 5. SIMD instruction set feature flags
void test_simd_features() {
    auto info = detect_cpu_hardware_info();

    // Modern x86_64 processors always support SSE and SSE2
#if defined(__x86_64__) || defined(_M_X64)
    assert(info.simd.sse);
    assert(info.simd.sse2);
#endif

    std::cout << "  [PASS] Test 5: SIMD feature flags verified (AVX: "
              << (info.simd.avx ? "YES" : "NO") << ", AVX2: "
              << (info.simd.avx2 ? "YES" : "NO") << ", FMA: "
              << (info.simd.fma ? "YES" : "NO") << ").\n";
}

// 6. JSON serialization accuracy
void test_json_serialization() {
    auto info = detect_cpu_hardware_info();
    std::string json = cpu_hardware_info_to_json(info);

    assert(!json.empty());
    assert(json.find("\"status\": \"ok\"") != std::string::npos);
    assert(json.find("\"service\": \"Hardware Capability Inspector\"") != std::string::npos);
    assert(json.find("\"cpu\"") != std::string::npos);
    assert(json.find("\"vendor\"") != std::string::npos);
    assert(json.find("\"cache\"") != std::string::npos);
    assert(json.find("\"line_size_bytes\"") != std::string::npos);
    assert(json.find("\"simd_features\"") != std::string::npos);
    assert(json.find("\"avx\"") != std::string::npos);

    std::cout << "  [PASS] Test 6: Hardware JSON serialization contains all required fields.\n";
}

// 7. Cache benchmark configuration validation
void test_cache_config_validation() {
    CacheBenchmarkConfig cfg;
    assert(validate_cache_benchmark_config(cfg).empty());

    // Invalid buffer size
    cfg.buffer_size_mb = 0;
    assert(!validate_cache_benchmark_config(cfg).empty());
    cfg.buffer_size_mb = 128;
    assert(!validate_cache_benchmark_config(cfg).empty());
    cfg.buffer_size_mb = 8;

    // Invalid repetitions
    cfg.repetitions = 0;
    assert(!validate_cache_benchmark_config(cfg).empty());
    cfg.repetitions = 20;
    assert(!validate_cache_benchmark_config(cfg).empty());
    cfg.repetitions = 3;

    // Invalid warmup passes
    cfg.warmup_passes = -1;
    assert(!validate_cache_benchmark_config(cfg).empty());
    cfg.warmup_passes = 10;
    assert(!validate_cache_benchmark_config(cfg).empty());
    cfg.warmup_passes = 1;

    // Invalid strides
    cfg.strides.clear();
    assert(!validate_cache_benchmark_config(cfg).empty());
    cfg.strides = {0, 2};
    assert(!validate_cache_benchmark_config(cfg).empty());
    cfg.strides = {1, 9999};
    assert(!validate_cache_benchmark_config(cfg).empty());

    std::cout << "  [PASS] Test 7: Cache benchmark configuration validation rejects out-of-bounds parameters.\n";
}

// 8. Cache benchmark JSON configuration parsing
void test_cache_config_json_parsing() {
    CacheBenchmarkConfig cfg;
    std::string err;

    // Valid JSON
    std::string valid_json = "{\"buffer_size_mb\": 8, \"repetitions\": 2, \"warmup_passes\": 1, \"strides\": [1, 4, 16]}";
    assert(parse_cache_benchmark_json(valid_json, cfg, err));
    assert(cfg.buffer_size_mb == 8);
    assert(cfg.repetitions == 2);
    assert(cfg.warmup_passes == 1);
    assert(cfg.strides.size() == 3);
    assert(cfg.strides[0] == 1);
    assert(cfg.strides[1] == 4);
    assert(cfg.strides[2] == 16);

    // Empty JSON keeps defaults
    CacheBenchmarkConfig def_cfg;
    assert(parse_cache_benchmark_json("{}", def_cfg, err));
    assert(def_cfg.buffer_size_mb == 16);
    assert(def_cfg.repetitions == 3);

    // Malformed JSON is rejected
    CacheBenchmarkConfig bad_cfg;
    assert(!parse_cache_benchmark_json("{buffer_size_mb: 8}", bad_cfg, err));
    assert(!err.empty());

    std::cout << "  [PASS] Test 8: Cache benchmark JSON configuration parsed correctly.\n";
}

// 9. Cache benchmark execution with 2 MB buffer
void test_cache_benchmark_execution() {
    CacheBenchmarkConfig cfg;
    cfg.buffer_size_mb = 2; // 2 MB buffer
    cfg.repetitions = 2;
    cfg.warmup_passes = 1;
    cfg.strides = {1, 2, 4, 8};

    auto res = execute_cache_benchmark(cfg);

    assert(res.success);
    assert(res.error_message.empty());
    assert(res.total_elements == (2 * 1024 * 1024) / sizeof(double));
    assert(res.buffer_bytes == 2 * 1024 * 1024);
    assert(res.stride_results.size() == 4);
    assert(res.baseline_time_ms > 0.0);
    assert(res.checksum != 0.0);

    std::cout << "  [PASS] Test 9: Cache benchmark executed successfully ("
              << res.total_elements << " elements, 4 strides).\n";
}

// 10. Cache benchmark metrics validity
void test_cache_benchmark_metrics() {
    CacheBenchmarkConfig cfg;
    cfg.buffer_size_mb = 2;
    cfg.repetitions = 2;
    cfg.warmup_passes = 1;
    cfg.strides = {1, 8};

    auto res = execute_cache_benchmark(cfg);

    assert(res.success);
    assert(res.stride_results.size() == 2);

    for (const auto& sr : res.stride_results) {
        assert(sr.median_time_ms > 0.0);
        assert(sr.bandwidth_gb_per_sec > 0.0);
        assert(sr.ns_per_access > 0.0);
        assert(sr.raw_times_ms.size() == 2);
    }

    // Stride 1 relative slowdown should be exactly 1.0
    assert(std::abs(res.stride_results[0].relative_slowdown - 1.0) < 1.0e-6);

    std::cout << "  [PASS] Test 10: Memory bandwidth and latency metrics calculated reliably ("
              << res.stride_results[0].bandwidth_gb_per_sec << " GB/s sequential, "
              << res.stride_results[1].bandwidth_gb_per_sec << " GB/s stride 8).\n";
}

// 11. Cache benchmark JSON serialization
void test_cache_benchmark_json_serialization() {
    CacheBenchmarkConfig cfg;
    cfg.buffer_size_mb = 1;
    cfg.repetitions = 1;
    cfg.warmup_passes = 0;
    cfg.strides = {1, 4};

    auto res = execute_cache_benchmark(cfg);
    std::string json = cache_benchmark_result_to_json(res);

    assert(!json.empty());
    assert(json.find("\"status\": \"ok\"") != std::string::npos);
    assert(json.find("\"service\": \"Cache & Memory Access Benchmark\"") != std::string::npos);
    assert(json.find("\"stride_results\"") != std::string::npos);
    assert(json.find("\"bandwidth_gb_per_sec\"") != std::string::npos);
    assert(json.find("\"ns_per_access\"") != std::string::npos);
    assert(json.find("\"relative_slowdown\"") != std::string::npos);
    assert(json.find("\"baseline\"") != std::string::npos);

    std::cout << "  [PASS] Test 11: Cache benchmark JSON serialization contains complete results.\n";
}

int main() {
    std::cout << "\n=======================================================\n";
    std::cout << "Running Unified Engineering Workbench Hardware Tests\n";
    std::cout << "=======================================================\n\n";

    test_detection_success();
    test_cpu_vendor_and_model();
    test_core_counts();
    test_cache_hierarchy();
    test_simd_features();
    test_json_serialization();
    test_cache_config_validation();
    test_cache_config_json_parsing();
    test_cache_benchmark_execution();
    test_cache_benchmark_metrics();
    test_cache_benchmark_json_serialization();

    std::cout << "\n=======================================================\n";
    std::cout << "All 11 Hardware Unit Tests Passed Successfully!\n";
    std::cout << "=======================================================\n\n";

    return 0;
}
