// ============================================================================
// Unified Engineering Workbench - Embedded System Integration (Task E)
// 
// File: embedded_workbench.hpp
// Purpose: C++17 Mock Hardware Adapter Engine for host-connected workbench:
//          - Microcontroller Board (STM32H753ZI ARM Cortex-M7)
//          - FPGA Development Board (Xilinx Artix-7 XC7A100T)
//          - JTAG/SWD Debug Adapter (FTDI FT2232H / High-Speed JTAG Bridge)
//
// HARDWARE SIMULATION NOTICE:
// All adapters, telemetry streams, and device behaviors are software-based
// simulations implemented in standard C++17. They simulate physical device
// interactions for educational and benchmarking purposes and are not physical
// hardware connections.
// ============================================================================

#ifndef WORKBENCH_EMBEDDED_WORKBENCH_HPP
#define WORKBENCH_EMBEDDED_WORKBENCH_HPP

#include <string>
#include <vector>
#include <memory>
#include <mutex>
#include <chrono>
#include <cstdint>

namespace workbench::embedded {

// ----------------------------------------------------------------------------
// Device Types & State Enums
// ----------------------------------------------------------------------------

enum class DeviceType {
    MCU,           // Target Microcontroller Board (STM32H7)
    FPGA,          // Target FPGA Development Board (Artix-7)
    JTAG_ADAPTER   // Host-connected JTAG/SWD Debug Adapter
};

enum class ConnectionState {
    DISCONNECTED,  // Device unattached or closed
    CONNECTING,    // Handshake in progress
    CONNECTED,     // Normal operational communication
    FAULT_STATE    // Latching fault or timeout occurred
};

enum class FaultType {
    NONE,                     // Normal operation
    CONNECTION_TIMEOUT,       // Handshake timeout / target unpowered
    CRC_COMMUNICATION_FAULT,  // Serial bus bit corruption / checksum mismatch
    VOLTAGE_RAIL_FAULT        // Undervoltage / brownout trip
};

// ----------------------------------------------------------------------------
// Data Structures
// ----------------------------------------------------------------------------

struct TelemetryData {
    double voltage_v{0.0};             // Primary rail voltage in Volts (e.g. 3.3V)
    double current_ma{0.0};            // Current draw in Milliamps (mA)
    double temperature_c{0.0};         // Core/die temperature in °C
    uint64_t tx_packets{0};            // Transmitted packet count
    uint64_t rx_packets{0};            // Received packet count
    uint64_t error_count{0};          // Error frame / CRC mismatch count
    uint64_t uptime_seconds{0};        // Connection uptime in seconds
    std::string link_status{"DOWN"};   // "HEALTHY", "DEGRADED", "DOWN", "TIMEOUT"
    std::string timestamp_iso{""};     // Formatted timestamp of last sample
    bool is_simulated{true};           // Explicit simulation flag
    std::string simulation_label{"[SIMULATED HARDWARE]"};
};

struct HardwareCapabilities {
    std::string architecture;          // e.g. "ARM Cortex-M7", "Xilinx Artix-7 28nm"
    std::string target_ic;             // e.g. "STM32H753ZIT6", "XC7A100T"
    std::string voltage_domains;       // e.g. "3.3V VDD, 1.2V Core"
    std::vector<std::string> supported_protocols; // e.g. {"JTAG", "SWD", "UART"}
    std::vector<std::string> clock_frequencies;   // e.g. {"1 MHz", "10 MHz", "30 MHz"}
    std::vector<std::string> connectors;          // e.g. {"ARM 10-pin 0.05\"", "USB-C"}
    uint32_t flash_size_kb{0};         // Onboard flash in KB
    uint32_t ram_size_kb{0};           // SRAM / Block RAM in KB
    std::string description;           // Detailed engineering overview
    bool is_simulated{true};
    std::string simulation_label{"[SIMULATED HARDWARE]"};
};

struct ConnectParams {
    uint32_t clock_frequency_khz{10000}; // Default 10 MHz
    uint32_t baud_rate{115200};          // Default 115200 bps
    bool simulate_timeout{false};        // When true, simulates connection timeout failure
    std::string target_voltage{"3.3V"};  // Target domain
};

// ----------------------------------------------------------------------------
// Base Mock Device Class
// ----------------------------------------------------------------------------

class EmbeddedDeviceBase {
public:
    virtual ~EmbeddedDeviceBase() = default;

    // Device Identifiers
    std::string id() const;
    std::string name() const;
    std::string serial_number() const;
    std::string firmware_version() const;
    DeviceType type() const;
    std::string type_string() const;

    // State Inspection
    ConnectionState state() const;
    std::string state_string() const;
    FaultType active_fault() const;
    std::string active_fault_string() const;
    std::string last_error() const;

    // Hardware Simulation Disclosure
    bool is_simulated() const { return true; }
    std::string simulation_label() const { return "[SIMULATED HARDWARE]"; }

    // Core Lifecycle Operations
    virtual bool connect(const ConnectParams& params = ConnectParams());
    virtual bool disconnect();

    // Capabilities and Telemetry Queries
    virtual HardwareCapabilities get_capabilities() const;
    virtual TelemetryData get_telemetry();

    // Fault Injection and Recovery (Requirement F)
    virtual bool inject_fault(FaultType fault, const std::string& custom_message = "");
    virtual bool recover_fault();

    // Reset device back to pristine initial state
    virtual void reset();

protected:
    EmbeddedDeviceBase(std::string id, std::string name, std::string serial,
                       std::string firmware, DeviceType type);

    // Derived classes customize nominal telemetry & capabilities
    virtual void init_capabilities() = 0;
    virtual void generate_telemetry_sample(TelemetryData& out) = 0;

    std::string id_;
    std::string name_;
    std::string serial_number_;
    std::string firmware_version_;
    DeviceType type_;

    ConnectionState state_{ConnectionState::DISCONNECTED};
    FaultType active_fault_{FaultType::NONE};
    std::string last_error_{""};

    TelemetryData telemetry_;
    HardwareCapabilities capabilities_;

    std::chrono::steady_clock::time_point connect_time_;
    uint32_t configured_clock_khz_{10000};
    uint32_t configured_baud_{115200};

    mutable std::mutex mutex_;
};

// ----------------------------------------------------------------------------
// Derived Device Adapters
// ----------------------------------------------------------------------------

// 1. Target Microcontroller Adapter (STM32H753ZI ARM Cortex-M7)
class McuAdapter : public EmbeddedDeviceBase {
public:
    McuAdapter();
protected:
    void init_capabilities() override;
    void generate_telemetry_sample(TelemetryData& out) override;
};

// 2. Target FPGA Development Adapter (Xilinx Artix-7 XC7A100T)
class FpgaAdapter : public EmbeddedDeviceBase {
public:
    FpgaAdapter();
protected:
    void init_capabilities() override;
    void generate_telemetry_sample(TelemetryData& out) override;
};

// 3. JTAG Debug & Telemetry Bridge Adapter (FTDI FT2232H / High-Speed Bridge)
class JtagAdapter : public EmbeddedDeviceBase {
public:
    JtagAdapter();
protected:
    void init_capabilities() override;
    void generate_telemetry_sample(TelemetryData& out) override;
};

// ----------------------------------------------------------------------------
// Workbench Device Manager (Singleton)
// ----------------------------------------------------------------------------

class EmbeddedWorkbenchManager {
public:
    static EmbeddedWorkbenchManager& instance();

    // Prevent copy/move
    EmbeddedWorkbenchManager(const EmbeddedWorkbenchManager&) = delete;
    EmbeddedWorkbenchManager& operator=(const EmbeddedWorkbenchManager&) = delete;

    // Discovery & Registry Access
    std::vector<std::shared_ptr<EmbeddedDeviceBase>> get_devices() const;
    std::shared_ptr<EmbeddedDeviceBase> get_device(const std::string& id) const;
    bool has_device(const std::string& id) const;

    // Reset all devices in the workbench
    void reset_all();

private:
    EmbeddedWorkbenchManager();
    void initialize_devices();

    std::vector<std::shared_ptr<EmbeddedDeviceBase>> devices_;
    mutable std::mutex manager_mutex_;
};

// ----------------------------------------------------------------------------
// JSON Serialization Helpers (for REST API & Diagnostics)
// ----------------------------------------------------------------------------

std::string device_to_json(const EmbeddedDeviceBase& device);
std::string device_list_to_json(const std::vector<std::shared_ptr<EmbeddedDeviceBase>>& devices);
std::string telemetry_to_json(const TelemetryData& t, const std::string& device_id);
std::string capabilities_to_json(const HardwareCapabilities& caps, const std::string& device_id);

// System specification metadata: Block diagram & Pin-voltage table
std::string get_workbench_specification_json();

} // namespace workbench::embedded

namespace workbench::http {
class Server;
}

namespace workbench::embedded {

// Register all Task E REST API routes with the HTTP server
void register_embedded_routes(workbench::http::Server& server);

} // namespace workbench::embedded

#endif // WORKBENCH_EMBEDDED_WORKBENCH_HPP
