// ============================================================================
// Unified Engineering Workbench - Hardware Capability Detection Header
//
// Purpose: Declares structures and routines for inspecting CPU hardware
//          architecture, cache topology (L1, L2, L3 sizes, line size),
//          and vector/SIMD instruction extensions (AVX, AVX2, FMA, SSE).
// ============================================================================

#ifndef WORKBENCH_HARDWARE_INFO_HPP
#define WORKBENCH_HARDWARE_INFO_HPP

#include <string>
#include <vector>
#include <cstdint>

namespace workbench {
namespace hardware {

// CPU Instruction Set Architecture (SIMD) Vector Extensions
struct SimdFeatures {
    bool sse      = false;
    bool sse2     = false;
    bool sse3     = false;
    bool ssse3    = false;
    bool sse4_1   = false;
    bool sse4_2   = false;
    bool avx      = false;
    bool avx2     = false;
    bool fma      = false;
    bool avx512f  = false;
};

// Information about a single cache level / type
struct CacheLevelInfo {
    int         level           = 0;          // 1, 2, or 3
    std::string type;                         // "Data", "Instruction", or "Unified"
    uint64_t    size_bytes      = 0;          // Cache capacity in bytes
    int         line_size_bytes = 64;         // Cache line size in bytes (typically 64)
    int         associativity   = 0;          // Cache associativity ways (if known)
};

// Summary of CPU and memory hierarchy architecture
struct CpuHardwareInfo {
    bool                        detection_success  = false;
    std::string                 error_message;
    std::string                 vendor;               // e.g. "GenuineIntel" or "AuthenticAMD"
    std::string                 brand_model;          // e.g. "Intel(R) Core(TM) Ultra 5 226V"
    std::string                 architecture;         // e.g. "x86_64" or "ARM64"
    int                         logical_cores      = 0; // Number of logical CPU threads
    int                         physical_cores     = 0; // Number of physical CPU cores (if known)
    int                         cache_line_size    = 64; // Common cache line size in bytes
    uint64_t                    l1_data_cache_size = 0;  // Per-core L1 data cache in bytes
    uint64_t                    l1_inst_cache_size = 0;  // Per-core L1 instruction cache in bytes
    uint64_t                    l2_cache_size      = 0;  // L2 cache size in bytes
    uint64_t                    l3_cache_size      = 0;  // Shared L3 cache size in bytes
    std::vector<CacheLevelInfo> cache_levels;         // Detailed list of all detected cache entities
    SimdFeatures                simd;                 // Supported vector instruction extensions
};

// Queries CPUID and system APIs to detect CPU architecture and cache topology
CpuHardwareInfo detect_cpu_hardware_info();

// Serializes CpuHardwareInfo to formatted JSON string
std::string cpu_hardware_info_to_json(const CpuHardwareInfo& info);

// ============================================================================
// Cache & Memory Access Benchmark Structures
// ============================================================================

// Configuration options for cache memory access benchmarking
struct CacheBenchmarkConfig {
    size_t           buffer_size_mb = 16;                 // Size of test array in MB (1 .. 64)
    int              repetitions    = 3;                  // Timed passes per stride (1 .. 10)
    int              warmup_passes  = 1;                  // Untimed warm-up passes (0 .. 3)
    std::vector<int> strides        = {1, 2, 4, 8, 16, 32, 64}; // Element strides to measure
};

// Result for a single stride pattern
struct StrideBenchmarkResult {
    int                 stride               = 1;     // Elements skipped per step
    size_t              elements_accessed    = 0;     // Total reads performed
    uint64_t            bytes_accessed       = 0;     // Total bytes transferred
    std::vector<double> raw_times_ms;                 // Individual pass durations [ms]
    double              median_time_ms       = 0.0;   // Median execution time [ms]
    double              min_time_ms          = 0.0;   // Minimum execution time [ms]
    double              max_time_ms          = 0.0;   // Maximum execution time [ms]
    double              bandwidth_gb_per_sec = 0.0;   // Memory throughput [GB/s]
    double              ns_per_access        = 0.0;   // Latency per individual read [ns]
    double              relative_slowdown    = 1.0;   // Slowdown vs Stride 1 (stride_time / stride1_time)
};

// Complete Cache & Memory Benchmark output
struct CacheBenchmarkResult {
    bool                               success = false;
    std::string                        error_message;
    CacheBenchmarkConfig               config;
    size_t                             total_elements = 0;   // Total elements in buffer
    size_t                             buffer_bytes   = 0;   // Buffer size in bytes
    std::vector<StrideBenchmarkResult> stride_results;
    double                             baseline_time_ms = 0.0; // Stride 1 time for reference
    double                             checksum         = 0.0; // Accumulator checksum to prevent DCE
};

// Validates benchmark configuration
std::string validate_cache_benchmark_config(const CacheBenchmarkConfig& config);

// Parses JSON string into CacheBenchmarkConfig
bool parse_cache_benchmark_json(const std::string& json_str, CacheBenchmarkConfig& out_cfg, std::string& out_err);

// Executes the memory access benchmark across strides
CacheBenchmarkResult execute_cache_benchmark(const CacheBenchmarkConfig& config);

// Serializes CacheBenchmarkResult to formatted JSON string
std::string cache_benchmark_result_to_json(const CacheBenchmarkResult& res);

} // namespace hardware
} // namespace workbench

#endif // WORKBENCH_HARDWARE_INFO_HPP
