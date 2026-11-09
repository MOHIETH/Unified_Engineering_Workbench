// ============================================================================
// Unified Engineering Workbench - Hardware Capability Detection Implementation
//
// Purpose: Inspects host CPU architecture, cache hierarchy (L1/L2/L3 sizes,
//          cache line size), and vector SIMD instructions using low-level
//          CPUID instructions and operating system processor APIs.
// ============================================================================

#include "hardware_info.hpp"

#include <thread>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <algorithm>
#include <cctype>

#if defined(_WIN32)
#include <windows.h>
#endif

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <cpuid.h>
#endif

namespace workbench {
namespace hardware {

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
    return (start < end) ? s.substr(start, end - start) : "";
}

} // anonymous namespace

// ============================================================================
// Detect CPU Information
// ============================================================================
CpuHardwareInfo detect_cpu_hardware_info() {
    CpuHardwareInfo info;
    info.detection_success = true;

    // 1. Logical core count via standard library
    unsigned int hc = std::thread::hardware_concurrency();
    info.logical_cores = (hc > 0) ? static_cast<int>(hc) : 1;

    // 2. Architecture detection
#if defined(__x86_64__) || defined(_M_X64)
    info.architecture = "x86_64 (64-bit)";
#elif defined(__i386__) || defined(_M_IX86)
    info.architecture = "x86 (32-bit)";
#elif defined(__aarch64__) || defined(_M_ARM64)
    info.architecture = "ARM64";
#elif defined(__arm__) || defined(_M_ARM)
    info.architecture = "ARM";
#else
    info.architecture = "Unknown Architecture";
#endif

    // 3. Low-level x86/x64 CPUID queries
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
    unsigned int eax = 0, ebx = 0, ecx = 0, edx = 0;

    // CPUID Leaf 0: Vendor String and Max Basic Leaf
    if (__get_cpuid(0, &eax, &ebx, &ecx, &edx)) {
        char vendor_buf[13] = {0};
        std::memcpy(vendor_buf + 0, &ebx, 4);
        std::memcpy(vendor_buf + 4, &edx, 4);
        std::memcpy(vendor_buf + 8, &ecx, 4);
        vendor_buf[12] = '\0';
        info.vendor = vendor_buf;

        unsigned int max_basic_leaf = eax;

        // CPUID Leaf 1: Feature Identifiers (SSE, AVX, FMA)
        if (max_basic_leaf >= 1 && __get_cpuid(1, &eax, &ebx, &ecx, &edx)) {
            info.simd.sse    = (edx & (1 << 25)) != 0;
            info.simd.sse2   = (edx & (1 << 26)) != 0;
            info.simd.sse3   = (ecx & (1 << 0))  != 0;
            info.simd.ssse3  = (ecx & (1 << 9))  != 0;
            info.simd.fma    = (ecx & (1 << 12)) != 0;
            info.simd.sse4_1 = (ecx & (1 << 19)) != 0;
            info.simd.sse4_2 = (ecx & (1 << 20)) != 0;
            info.simd.avx    = (ecx & (1 << 28)) != 0;
        }

        // CPUID Leaf 7, Subleaf 0: Extended Features (AVX2, AVX-512)
        if (max_basic_leaf >= 7 && __get_cpuid_count(7, 0, &eax, &ebx, &ecx, &edx)) {
            info.simd.avx2    = (ebx & (1 << 5))  != 0;
            info.simd.avx512f = (ebx & (1 << 16)) != 0;
        }
    }

    // CPUID Leaf 0x80000000: Extended Leaves (Processor Brand String)
    if (__get_cpuid(0x80000000, &eax, &ebx, &ecx, &edx) && eax >= 0x80000004) {
        char brand_buf[49] = {0};
        unsigned int b_eax, b_ebx, b_ecx, b_edx;

        __get_cpuid(0x80000002, &b_eax, &b_ebx, &b_ecx, &b_edx);
        std::memcpy(brand_buf + 0,  &b_eax, 4);
        std::memcpy(brand_buf + 4,  &b_ebx, 4);
        std::memcpy(brand_buf + 8,  &b_ecx, 4);
        std::memcpy(brand_buf + 12, &b_edx, 4);

        __get_cpuid(0x80000003, &b_eax, &b_ebx, &b_ecx, &b_edx);
        std::memcpy(brand_buf + 16, &b_eax, 4);
        std::memcpy(brand_buf + 20, &b_ebx, 4);
        std::memcpy(brand_buf + 24, &b_ecx, 4);
        std::memcpy(brand_buf + 28, &b_edx, 4);

        __get_cpuid(0x80000004, &b_eax, &b_ebx, &b_ecx, &b_edx);
        std::memcpy(brand_buf + 32, &b_eax, 4);
        std::memcpy(brand_buf + 36, &b_ebx, 4);
        std::memcpy(brand_buf + 40, &b_ecx, 4);
        std::memcpy(brand_buf + 44, &b_edx, 4);
        brand_buf[48] = '\0';

        info.brand_model = trim_str(brand_buf);
    }
#endif

    if (info.vendor.empty()) {
        info.vendor = "Standard x86/x64 Processor";
    }
    if (info.brand_model.empty()) {
        info.brand_model = "Generic x86_64 Processor";
    }

    // 4. Windows Cache Topology & Physical Core Detection
#if defined(_WIN32)
    DWORD buffer_size = 0;
    GetLogicalProcessorInformation(nullptr, &buffer_size);

    if (buffer_size > 0) {
        std::vector<SYSTEM_LOGICAL_PROCESSOR_INFORMATION> buffer(
            buffer_size / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION)
        );

        if (GetLogicalProcessorInformation(buffer.data(), &buffer_size)) {
            int physical_core_count = 0;

            for (const auto& item : buffer) {
                if (item.Relationship == RelationProcessorCore) {
                    ++physical_core_count;
                } else if (item.Relationship == RelationCache) {
                    CacheLevelInfo cl;
                    cl.level = static_cast<int>(item.Cache.Level);
                    cl.size_bytes = item.Cache.Size;
                    cl.line_size_bytes = (item.Cache.LineSize > 0) ? item.Cache.LineSize : 64;
                    cl.associativity = item.Cache.Associativity;

                    info.cache_line_size = cl.line_size_bytes;

                    switch (item.Cache.Type) {
                        case CacheData:
                            cl.type = "Data";
                            if (cl.level == 1 && (info.l1_data_cache_size == 0 || cl.size_bytes > info.l1_data_cache_size)) {
                                info.l1_data_cache_size = cl.size_bytes;
                            }
                            break;
                        case CacheInstruction:
                            cl.type = "Instruction";
                            if (cl.level == 1 && (info.l1_inst_cache_size == 0 || cl.size_bytes > info.l1_inst_cache_size)) {
                                info.l1_inst_cache_size = cl.size_bytes;
                            }
                            break;
                        case CacheUnified:
                        default:
                            cl.type = "Unified";
                            if (cl.level == 2 && (info.l2_cache_size == 0 || cl.size_bytes > info.l2_cache_size)) {
                                info.l2_cache_size = cl.size_bytes;
                            } else if (cl.level == 3 && (info.l3_cache_size == 0 || cl.size_bytes > info.l3_cache_size)) {
                                info.l3_cache_size = cl.size_bytes;
                            }
                            break;
                    }

                    info.cache_levels.push_back(cl);
                }
            }

            info.physical_cores = physical_core_count;
        }
    }
#endif

    // Fallback: If cache sizes could not be detected, populate standard x86 defaults
    if (info.l1_data_cache_size == 0) info.l1_data_cache_size = 32 * 1024;      // 32 KB
    if (info.l1_inst_cache_size == 0) info.l1_inst_cache_size = 32 * 1024;      // 32 KB
    if (info.l2_cache_size == 0)      info.l2_cache_size      = 512 * 1024;     // 512 KB
    if (info.l3_cache_size == 0)      info.l3_cache_size      = 8 * 1024 * 1024;// 8 MB
    if (info.physical_cores == 0)     info.physical_cores     = info.logical_cores;

    return info;
}

// ============================================================================
// Serialize to JSON
// ============================================================================
std::string cpu_hardware_info_to_json(const CpuHardwareInfo& info) {
    std::ostringstream json;

    json << "{\n";
    json << "  \"status\": \"" << (info.detection_success ? "ok" : "error") << "\",\n";
    json << "  \"service\": \"Hardware Capability Inspector\",\n";

    // CPU Profile
    json << "  \"cpu\": {\n";
    json << "    \"vendor\": \"" << info.vendor << "\",\n";
    json << "    \"brand_model\": \"" << info.brand_model << "\",\n";
    json << "    \"architecture\": \"" << info.architecture << "\",\n";
    json << "    \"logical_cores\": " << info.logical_cores << ",\n";
    json << "    \"physical_cores\": " << info.physical_cores << "\n";
    json << "  },\n";

    // Cache Topology
    json << "  \"cache\": {\n";
    json << "    \"line_size_bytes\": " << info.cache_line_size << ",\n";
    json << "    \"l1_data_bytes\": " << info.l1_data_cache_size << ",\n";
    json << "    \"l1_data_kb\": " << (info.l1_data_cache_size / 1024) << ",\n";
    json << "    \"l1_instruction_bytes\": " << info.l1_inst_cache_size << ",\n";
    json << "    \"l1_instruction_kb\": " << (info.l1_inst_cache_size / 1024) << ",\n";
    json << "    \"l2_bytes\": " << info.l2_cache_size << ",\n";
    json << "    \"l2_kb\": " << (info.l2_cache_size / 1024) << ",\n";
    json << "    \"l3_bytes\": " << info.l3_cache_size << ",\n";
    json << "    \"l3_mb\": " << (static_cast<double>(info.l3_cache_size) / (1024.0 * 1024.0)) << "\n";
    json << "  },\n";

    // SIMD Vector Features
    json << "  \"simd_features\": {\n";
    json << "    \"sse\": " << (info.simd.sse ? "true" : "false") << ",\n";
    json << "    \"sse2\": " << (info.simd.sse2 ? "true" : "false") << ",\n";
    json << "    \"sse3\": " << (info.simd.sse3 ? "true" : "false") << ",\n";
    json << "    \"ssse3\": " << (info.simd.ssse3 ? "true" : "false") << ",\n";
    json << "    \"sse4_1\": " << (info.simd.sse4_1 ? "true" : "false") << ",\n";
    json << "    \"sse4_2\": " << (info.simd.sse4_2 ? "true" : "false") << ",\n";
    json << "    \"avx\": " << (info.simd.avx ? "true" : "false") << ",\n";
    json << "    \"avx2\": " << (info.simd.avx2 ? "true" : "false") << ",\n";
    json << "    \"fma\": " << (info.simd.fma ? "true" : "false") << ",\n";
    json << "    \"avx512f\": " << (info.simd.avx512f ? "true" : "false") << "\n";
    json << "  }\n";

    json << "}\n";
    return json.str();
}

// ============================================================================
// Cache Benchmark Parameter Validation
// ============================================================================
std::string validate_cache_benchmark_config(const CacheBenchmarkConfig& config) {
    if (config.buffer_size_mb < 1 || config.buffer_size_mb > 64) {
        return "Invalid buffer size: must be between 1 MB and 64 MB (got " +
               std::to_string(config.buffer_size_mb) + " MB).";
    }
    if (config.repetitions < 1 || config.repetitions > 10) {
        return "Invalid repetitions: must be between 1 and 10 passes (got " +
               std::to_string(config.repetitions) + ").";
    }
    if (config.warmup_passes < 0 || config.warmup_passes > 3) {
        return "Invalid warm-up passes: must be between 0 and 3 passes (got " +
               std::to_string(config.warmup_passes) + ").";
    }
    if (config.strides.empty()) {
        return "Invalid stride configuration: strides list cannot be empty.";
    }
    for (int s : config.strides) {
        if (s < 1 || s > 512) {
            return "Invalid stride value: stride must be between 1 and 512 elements (got " +
                   std::to_string(s) + ").";
        }
    }
    return "";
}

// ============================================================================
// Parse Cache Benchmark JSON Configuration
// ============================================================================
bool parse_cache_benchmark_json(const std::string& json_str, CacheBenchmarkConfig& out_cfg, std::string& out_err) {
    out_cfg = CacheBenchmarkConfig(); // Load defaults
    out_err.clear();

    std::string trimmed = trim_str(json_str);
    if (trimmed.empty() || trimmed == "{}") {
        return true;
    }

    if (trimmed.front() != '{' || trimmed.back() != '}') {
        out_err = "Malformed JSON: expected object enclosed in '{ ... }'.";
        return false;
    }

    std::string content = trimmed.substr(1, trimmed.size() - 2);
    size_t i = 0;

    auto parse_int = [](const std::string& s, int& val) -> bool {
        if (s.empty()) return false;
        char* endp = nullptr;
        long v = std::strtol(s.c_str(), &endp, 10);
        if (endp == s.c_str() || *endp != '\0') return false;
        val = static_cast<int>(v);
        return true;
    };

    while (i < content.size()) {
        while (i < content.size() && (std::isspace(static_cast<unsigned char>(content[i])) || content[i] == ',')) ++i;
        if (i >= content.size()) break;

        if (content[i] != '"') {
            out_err = "Malformed JSON: expected quote before property name.";
            return false;
        }
        size_t key_start = ++i;
        size_t key_end = content.find('"', key_start);
        if (key_end == std::string::npos) {
            out_err = "Malformed JSON: unterminated key string.";
            return false;
        }
        std::string key = content.substr(key_start, key_end - key_start);
        i = key_end + 1;

        while (i < content.size() && std::isspace(static_cast<unsigned char>(content[i]))) ++i;
        if (i >= content.size() || content[i] != ':') {
            out_err = "Malformed JSON: expected ':' after key '" + key + "'.";
            return false;
        }
        ++i; // skip ':'

        while (i < content.size() && std::isspace(static_cast<unsigned char>(content[i]))) ++i;
        if (i >= content.size()) {
            out_err = "Malformed JSON: missing value for key '" + key + "'.";
            return false;
        }

        if (key == "strides") {
            if (content[i] != '[') {
                out_err = "Invalid value for 'strides': expected array '[ ... ]'.";
                return false;
            }
            size_t arr_end = content.find(']', i);
            if (arr_end == std::string::npos) {
                out_err = "Malformed JSON: unterminated array in 'strides'.";
                return false;
            }
            std::string arr_str = content.substr(i + 1, arr_end - i - 1);
            i = arr_end + 1;

            out_cfg.strides.clear();
            std::stringstream ss(arr_str);
            std::string item;
            while (std::getline(ss, item, ',')) {
                std::string t_item = trim_str(item);
                if (!t_item.empty()) {
                    int val = 0;
                    if (!parse_int(t_item, val) || val < 1) {
                        out_err = "Invalid stride in array: expected positive integer, got '" + t_item + "'.";
                        return false;
                    }
                    out_cfg.strides.push_back(val);
                }
            }
            if (out_cfg.strides.empty()) {
                out_cfg.strides = {1, 2, 4, 8, 16, 32, 64};
            }
        } else {
            size_t val_start = i;
            while (i < content.size() && content[i] != ',' && content[i] != '}') {
                ++i;
            }
            std::string val_str = trim_str(content.substr(val_start, i - val_start));
            int int_val = 0;

            if (key == "buffer_size_mb" || key == "size_mb") {
                if (!parse_int(val_str, int_val)) {
                    out_err = "Invalid value for '" + key + "': expected integer, got '" + val_str + "'.";
                    return false;
                }
                out_cfg.buffer_size_mb = static_cast<size_t>(int_val);
            } else if (key == "repetitions") {
                if (!parse_int(val_str, int_val)) {
                    out_err = "Invalid value for 'repetitions': expected integer, got '" + val_str + "'.";
                    return false;
                }
                out_cfg.repetitions = int_val;
            } else if (key == "warmup_passes") {
                if (!parse_int(val_str, int_val)) {
                    out_err = "Invalid value for 'warmup_passes': expected integer, got '" + val_str + "'.";
                    return false;
                }
                out_cfg.warmup_passes = int_val;
            }
        }
    }
    return true;
}

// ============================================================================
// Execute Cache & Memory Access Benchmark
// ============================================================================
CacheBenchmarkResult execute_cache_benchmark(const CacheBenchmarkConfig& config) {
    CacheBenchmarkResult result;
    result.config = config;

    std::string err = validate_cache_benchmark_config(config);
    if (!err.empty()) {
        result.success = false;
        result.error_message = err;
        return result;
    }

    // Number of 64-bit double elements
    size_t num_elements = (config.buffer_size_mb * 1024 * 1024) / sizeof(double);
    result.total_elements = num_elements;
    result.buffer_bytes = num_elements * sizeof(double);

    // Allocate contiguous buffer
    std::vector<double> buffer;
    try {
        buffer.resize(num_elements);
    } catch (const std::exception& ex) {
        result.success = false;
        result.error_message = "Failed to allocate memory buffer: " + std::string(ex.what());
        return result;
    }

    // Initialize buffer with deterministic non-zero values
    for (size_t i = 0; i < num_elements; ++i) {
        buffer[i] = 1.0001 + static_cast<double>(i % 100) * 0.001;
    }

    // Optional untimed warm-up passes
    double warmup_checksum = 0.0;
    for (int wp = 0; wp < config.warmup_passes; ++wp) {
        for (size_t i = 0; i < num_elements; ++i) {
            warmup_checksum += buffer[i];
        }
#if defined(__GNUC__) || defined(__clang__)
        __asm__ volatile("" : "+r"(warmup_checksum) : : "memory");
#endif
    }

    double total_checksum = warmup_checksum;
    double baseline_median_time_ms = 0.0;

    for (int stride : config.strides) {
        StrideBenchmarkResult sr;
        sr.stride = stride;
        sr.elements_accessed = num_elements;
        sr.bytes_accessed = num_elements * sizeof(double);
        sr.raw_times_ms.reserve(config.repetitions);

        for (int rep = 0; rep < config.repetitions; ++rep) {
            double pass_sum = 0.0;

            auto t_start = std::chrono::steady_clock::now();

            // Interleaved traversal: visits all num_elements across stride sub-passes
            for (int offset = 0; offset < stride; ++offset) {
                for (size_t i = offset; i < num_elements; i += stride) {
                    pass_sum += buffer[i];
                }
            }

            auto t_end = std::chrono::steady_clock::now();

            // Prevent dead code elimination
#if defined(__GNUC__) || defined(__clang__)
            __asm__ volatile("" : "+r"(pass_sum) : : "memory");
#endif
            total_checksum += pass_sum;

            double elapsed_ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();
            sr.raw_times_ms.push_back(elapsed_ms);
        }

        // Compute median, min, max
        std::vector<double> sorted = sr.raw_times_ms;
        std::sort(sorted.begin(), sorted.end());
        sr.min_time_ms = sorted.front();
        sr.max_time_ms = sorted.back();
        size_t n = sorted.size();
        if (n % 2 == 1) {
            sr.median_time_ms = sorted[n / 2];
        } else {
            sr.median_time_ms = 0.5 * (sorted[n / 2 - 1] + sorted[n / 2]);
        }

        // Calculate bandwidth in GB/s and latency per access in ns
        if (sr.median_time_ms > 1.0e-9) {
            double total_gb = static_cast<double>(sr.bytes_accessed) / 1.0e9;
            double seconds = sr.median_time_ms / 1000.0;
            sr.bandwidth_gb_per_sec = total_gb / seconds;
            sr.ns_per_access = (sr.median_time_ms * 1.0e6) / static_cast<double>(sr.elements_accessed);
        } else {
            sr.bandwidth_gb_per_sec = 0.0;
            sr.ns_per_access = 0.0;
        }

        if (stride == 1) {
            baseline_median_time_ms = sr.median_time_ms;
            sr.relative_slowdown = 1.0;
        } else {
            sr.relative_slowdown = (baseline_median_time_ms > 1.0e-9)
                                   ? (sr.median_time_ms / baseline_median_time_ms)
                                   : 1.0;
        }

        result.stride_results.push_back(sr);
    }

    result.baseline_time_ms = baseline_median_time_ms;
    result.checksum = total_checksum;
    result.success = true;
    return result;
}

// ============================================================================
// Serialize Cache Benchmark Result to JSON
// ============================================================================
std::string cache_benchmark_result_to_json(const CacheBenchmarkResult& res) {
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
    json << "  \"service\": \"Cache & Memory Access Benchmark\",\n";

    // Configuration
    json << "  \"configuration\": {\n";
    json << "    \"buffer_size_mb\": " << res.config.buffer_size_mb << ",\n";
    json << "    \"buffer_bytes\": " << res.buffer_bytes << ",\n";
    json << "    \"total_elements\": " << res.total_elements << ",\n";
    json << "    \"element_type\": \"Float64 (8 bytes)\",\n";
    json << "    \"repetitions\": " << res.config.repetitions << ",\n";
    json << "    \"warmup_passes\": " << res.config.warmup_passes << ",\n";
    json << "    \"strides\": [";
    for (size_t i = 0; i < res.config.strides.size(); ++i) {
        json << res.config.strides[i];
        if (i + 1 < res.config.strides.size()) json << ", ";
    }
    json << "]\n";
    json << "  },\n";

    // Baseline metrics
    json << "  \"baseline\": {\n";
    json << "    \"stride_1_median_ms\": " << res.baseline_time_ms << ",\n";
    json << "    \"checksum\": " << res.checksum << "\n";
    json << "  },\n";

    // Stride results array
    json << "  \"stride_results\": [\n";
    for (size_t i = 0; i < res.stride_results.size(); ++i) {
        const auto& sr = res.stride_results[i];
        json << "    {\n";
        json << "      \"stride\": " << sr.stride << ",\n";
        json << "      \"bytes_per_step\": " << (sr.stride * 8) << ",\n";
        json << "      \"elements_accessed\": " << sr.elements_accessed << ",\n";
        json << "      \"bytes_accessed\": " << sr.bytes_accessed << ",\n";
        json << "      \"median_time_ms\": " << sr.median_time_ms << ",\n";
        json << "      \"min_time_ms\": " << sr.min_time_ms << ",\n";
        json << "      \"max_time_ms\": " << sr.max_time_ms << ",\n";
        json << "      \"bandwidth_gb_per_sec\": " << sr.bandwidth_gb_per_sec << ",\n";
        json << "      \"ns_per_access\": " << sr.ns_per_access << ",\n";
        json << "      \"relative_slowdown\": " << sr.relative_slowdown << ",\n";
        json << "      \"raw_times_ms\": [";
        for (size_t j = 0; j < sr.raw_times_ms.size(); ++j) {
            json << sr.raw_times_ms[j];
            if (j + 1 < sr.raw_times_ms.size()) json << ", ";
        }
        json << "]\n";
        json << "    }";
        if (i + 1 < res.stride_results.size()) json << ",";
        json << "\n";
    }
    json << "  ]\n";
    json << "}\n";

    return json.str();
}

} // namespace hardware
} // namespace workbench
