// ============================================================================
// Unified Engineering Workbench - Embedded System Integration (Task E)
// 
// File: embedded_workbench.cpp
// Purpose: Implementation of C++17 Mock Hardware Adapters for:
//          - Microcontroller board (STM32H753ZI ARM Cortex-M7)
//          - FPGA development board (Xilinx Artix-7 XC7A100T)
//          - JTAG debug adapter (FTDI FT2232H)
//
// HARDWARE SIMULATION NOTICE:
// All telemetry values, device states, fault behaviors, and hardware metrics
// are simulated in standard C++17 software for verification and benchmarking.
// ============================================================================

#include "embedded_workbench.hpp"
#include "httplib.hpp"

#include <sstream>
#include <iomanip>
#include <cmath>
#include <random>

namespace workbench::embedded {

// ----------------------------------------------------------------------------
// EmbeddedDeviceBase Implementation
// ----------------------------------------------------------------------------

EmbeddedDeviceBase::EmbeddedDeviceBase(std::string id, std::string name,
                                       std::string serial, std::string firmware,
                                       DeviceType type)
    : id_(std::move(id)),
      name_(std::move(name)),
      serial_number_(std::move(serial)),
      firmware_version_(std::move(firmware)),
      type_(type) {}

std::string EmbeddedDeviceBase::id() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return id_;
}

std::string EmbeddedDeviceBase::name() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return name_;
}

std::string EmbeddedDeviceBase::serial_number() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return serial_number_;
}

std::string EmbeddedDeviceBase::firmware_version() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return firmware_version_;
}

DeviceType EmbeddedDeviceBase::type() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return type_;
}

std::string EmbeddedDeviceBase::type_string() const {
    switch (type_) {
        case DeviceType::MCU:          return "Microcontroller Board";
        case DeviceType::FPGA:         return "FPGA Development Board";
        case DeviceType::JTAG_ADAPTER: return "JTAG Debug Adapter";
    }
    return "Unknown";
}

ConnectionState EmbeddedDeviceBase::state() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return state_;
}

std::string EmbeddedDeviceBase::state_string() const {
    std::lock_guard<std::mutex> lock(mutex_);
    switch (state_) {
        case ConnectionState::DISCONNECTED: return "DISCONNECTED";
        case ConnectionState::CONNECTING:   return "CONNECTING";
        case ConnectionState::CONNECTED:    return "CONNECTED";
        case ConnectionState::FAULT_STATE:  return "ERROR";
    }
    return "UNKNOWN";
}

FaultType EmbeddedDeviceBase::active_fault() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return active_fault_;
}

std::string EmbeddedDeviceBase::active_fault_string() const {
    std::lock_guard<std::mutex> lock(mutex_);
    switch (active_fault_) {
        case FaultType::NONE:                    return "NONE";
        case FaultType::CONNECTION_TIMEOUT:      return "CONNECTION_TIMEOUT";
        case FaultType::CRC_COMMUNICATION_FAULT: return "CRC_COMMUNICATION_FAULT";
        case FaultType::VOLTAGE_RAIL_FAULT:      return "VOLTAGE_RAIL_FAULT";
    }
    return "UNKNOWN";
}

std::string EmbeddedDeviceBase::last_error() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return last_error_;
}

bool EmbeddedDeviceBase::connect(const ConnectParams& params) {
    std::lock_guard<std::mutex> lock(mutex_);

    // Already connected?
    if (state_ == ConnectionState::CONNECTED) {
        return true;
    }

    state_ = ConnectionState::CONNECTING;

    // Simulated recoverable failure: Handshake timeout (Requirement F)
    if (params.simulate_timeout) {
        state_ = ConnectionState::FAULT_STATE;
        active_fault_ = FaultType::CONNECTION_TIMEOUT;
        last_error_ = "TIMEOUT: Target handshake timed out after 2500ms. No ACK on SWD/JTAG line. Verify target VREF and cable integrity.";
        telemetry_.link_status = "TIMEOUT";
        telemetry_.error_count += 1;
        return false;
    }

    // Normal successful connection
    configured_clock_khz_ = params.clock_frequency_khz;
    configured_baud_ = params.baud_rate;
    connect_time_ = std::chrono::steady_clock::now();
    state_ = ConnectionState::CONNECTED;
    active_fault_ = FaultType::NONE;
    last_error_ = "";
    telemetry_.link_status = "HEALTHY";

    // Generate initial telemetry
    generate_telemetry_sample(telemetry_);
    return true;
}

bool EmbeddedDeviceBase::disconnect() {
    std::lock_guard<std::mutex> lock(mutex_);
    state_ = ConnectionState::DISCONNECTED;
    active_fault_ = FaultType::NONE;
    last_error_ = "";
    telemetry_.link_status = "DOWN";
    telemetry_.voltage_v = 0.0;
    telemetry_.current_ma = 0.0;
    return true;
}

HardwareCapabilities EmbeddedDeviceBase::get_capabilities() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return capabilities_;
}

TelemetryData EmbeddedDeviceBase::get_telemetry() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ == ConnectionState::CONNECTED) {
        auto now = std::chrono::steady_clock::now();
        telemetry_.uptime_seconds = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::seconds>(now - connect_time_).count()
        );
        generate_telemetry_sample(telemetry_);
    }
    return telemetry_;
}

bool EmbeddedDeviceBase::inject_fault(FaultType fault, const std::string& custom_message) {
    std::lock_guard<std::mutex> lock(mutex_);
    active_fault_ = fault;
    state_ = ConnectionState::FAULT_STATE;
    telemetry_.error_count += 1;

    if (!custom_message.empty()) {
        last_error_ = custom_message;
    } else {
        switch (fault) {
            case FaultType::CONNECTION_TIMEOUT:
                last_error_ = "TIMEOUT: JTAG TAP communication timed out after 2500ms. Target device not responding on TDO.";
                telemetry_.link_status = "TIMEOUT";
                break;
            case FaultType::CRC_COMMUNICATION_FAULT:
                last_error_ = "CRC_FAULT: Telemetry checksum mismatch on serial bus. Received 0xDE7A, expected 0xA19B. Signal integrity degraded.";
                telemetry_.link_status = "DEGRADED";
                break;
            case FaultType::VOLTAGE_RAIL_FAULT:
                last_error_ = "UNDERVOLTAGE: Target rail dropped below brownout threshold (2.75V < 2.97V). Potential short circuit or excessive load.";
                telemetry_.link_status = "FAULT";
                break;
            case FaultType::NONE:
                last_error_ = "";
                telemetry_.link_status = "HEALTHY";
                state_ = ConnectionState::CONNECTED;
                break;
        }
    }
    return true;
}

bool EmbeddedDeviceBase::recover_fault() {
    std::lock_guard<std::mutex> lock(mutex_);
    active_fault_ = FaultType::NONE;
    last_error_ = "";
    state_ = ConnectionState::CONNECTED;
    telemetry_.link_status = "HEALTHY";
    connect_time_ = std::chrono::steady_clock::now();
    generate_telemetry_sample(telemetry_);
    return true;
}

void EmbeddedDeviceBase::reset() {
    std::lock_guard<std::mutex> lock(mutex_);
    state_ = ConnectionState::DISCONNECTED;
    active_fault_ = FaultType::NONE;
    last_error_ = "";
    telemetry_ = TelemetryData();
    telemetry_.link_status = "DOWN";
    configured_clock_khz_ = 10000;
    configured_baud_ = 115200;
}

// ----------------------------------------------------------------------------
// 1. Target Microcontroller Adapter (STM32H753ZI)
// ----------------------------------------------------------------------------

McuAdapter::McuAdapter()
    : EmbeddedDeviceBase("mcu-stm32h7",
                         "STM32H753ZI Microcontroller Board",
                         "STM32H7-SN-2026-8819",
                         "v2.4.1-sim",
                         DeviceType::MCU) {
    init_capabilities();
    reset();
}

void McuAdapter::init_capabilities() {
    capabilities_.architecture = "ARM Cortex-M7 (32-bit RISC @ 480 MHz)";
    capabilities_.target_ic = "STM32H753ZIT6 (LQFP-144)";
    capabilities_.voltage_domains = "3.30V VDD (I/O & Peripherals), 1.20V VCORE (Internal LDO)";
    capabilities_.supported_protocols = {
        "SWD (Serial Wire Debug)",
        "JTAG (IEEE 1149.1)",
        "UART (CDC ACM @ 115200 - 921600 bps)",
        "SPI (Master/Slave up to 50 MHz)",
        "I2C (Fast Mode Plus 1 MHz)",
        "CAN-FD (ISO 11898-1:2015)"
    };
    capabilities_.clock_frequencies = {
        "1.0 MHz (Low-power debug)",
        "5.0 MHz (Standard SWD)",
        "10.0 MHz (High-speed debug)",
        "20.0 MHz (Direct JTAG)"
    };
    capabilities_.connectors = {
        "Standard ARM 10-pin 0.05\" (1.27mm) JTAG/SWD Header",
        "USB Type-C (Virtual COM Port + 5V VBUS)",
        "Arduino Uno V3 Extension Headers",
        "ST Zio morpho extension connectors"
    };
    capabilities_.flash_size_kb = 2048; // 2 MB Dual-Bank Flash
    capabilities_.ram_size_kb = 1024;   // 1 MB SRAM (Axi, ITCM, DTCM)
    capabilities_.description = 
        "High-performance ARM Cortex-M7 microcontroller target board featuring 480 MHz operation, "
        "double-precision FPU, CoreSight embedded trace, and 3.3V logic domain with level-shifted JTAG daisy-chaining.";
}

void McuAdapter::generate_telemetry_sample(TelemetryData& out) {
    // Deterministic pseudo-random variation based on packet counter
    out.tx_packets += 12;
    out.rx_packets += 14;

    // Realistic small fluctuations around nominal 3.30V and 38.5°C
    double jitter = std::sin(static_cast<double>(out.tx_packets) * 0.1) * 0.012;
    out.voltage_v = 3.300 + jitter;
    out.current_ma = 142.5 + std::cos(static_cast<double>(out.rx_packets) * 0.15) * 4.2;
    out.temperature_c = 38.2 + std::sin(static_cast<double>(out.tx_packets) * 0.05) * 0.6;
    out.is_simulated = true;
    out.simulation_label = "[SIMULATED HARDWARE]";
}

// ----------------------------------------------------------------------------
// 2. Target FPGA Development Adapter (Xilinx Artix-7 XC7A100T)
// ----------------------------------------------------------------------------

FpgaAdapter::FpgaAdapter()
    : EmbeddedDeviceBase("fpga-artix7",
                         "Xilinx Artix-7 XC7A100T FPGA Board",
                         "XC7A-SN-2026-4402",
                         "v1.8.0-sim",
                         DeviceType::FPGA) {
    init_capabilities();
    reset();
}

void FpgaAdapter::init_capabilities() {
    capabilities_.architecture = "Xilinx Artix-7 28nm FPGA Fabric (101,440 Logic Cells)";
    capabilities_.target_ic = "XC7A100T-1CSG324C";
    capabilities_.voltage_domains = "1.00V VCCINT (Core), 1.80V VCCAUX / VCCO (Banks 14/15), 3.30V VCCO (Bank 0)";
    capabilities_.supported_protocols = {
        "JTAG (IEEE 1149.1 TAP Controller)",
        "Quad-SPI Configuration Flash (x4 Mode)",
        "AXI4-Lite Register Interface",
        "High-Speed UART Telemetry (921600 bps)",
        "PMOD Synchronous Serial"
    };
    capabilities_.clock_frequencies = {
        "1.0 MHz (Safe Boundary Scan)",
        "10.0 MHz (Standard Configuration)",
        "25.0 MHz (High-speed JTAG)",
        "30.0 MHz (Max JTAG TAP TCK)"
    };
    capabilities_.connectors = {
        "Standard Xilinx 14-pin 2.0mm JTAG Header",
        "Digilent PMOD 12-pin Headers (x4)",
        "USB Type-C Host Configuration & Power",
        "100 MHz Low-Jitter Oscillator Input"
    };
    capabilities_.flash_size_kb = 16384; // 16 MB SPI Flash
    capabilities_.ram_size_kb = 4860;    // 4,860 Kb Block RAM (135 x 36Kb tiles)
    capabilities_.description =
        "Xilinx Artix-7 XC7A100T FPGA development platform with dual-domain 1.0V core and 1.8V auxiliary/IO, "
        "interfacing with the JTAG master chain through bidirectional level shifters and 16MB configuration flash.";
}

void FpgaAdapter::generate_telemetry_sample(TelemetryData& out) {
    out.tx_packets += 24;
    out.rx_packets += 28;

    double jitter = std::sin(static_cast<double>(out.tx_packets) * 0.08) * 0.008;
    out.voltage_v = 1.800 + jitter; // Reporting 1.8V I/O domain
    out.current_ma = 385.0 + std::cos(static_cast<double>(out.tx_packets) * 0.1) * 12.5;
    out.temperature_c = 46.5 + std::sin(static_cast<double>(out.rx_packets) * 0.04) * 0.9;
    out.is_simulated = true;
    out.simulation_label = "[SIMULATED HARDWARE]";
}

// ----------------------------------------------------------------------------
// 3. JTAG Debug & Telemetry Bridge Adapter (FTDI FT2232H)
// ----------------------------------------------------------------------------

JtagAdapter::JtagAdapter()
    : EmbeddedDeviceBase("jtag-ft2232h",
                         "High-Speed JTAG/SWD Debug Adapter",
                         "JTAG-SN-2026-0031",
                         "v3.1.2-sim",
                         DeviceType::JTAG_ADAPTER) {
    init_capabilities();
    reset();
}

void JtagAdapter::init_capabilities() {
    capabilities_.architecture = "Dual-Channel USB 2.0 High-Speed Multi-Protocol Synchronous Serial Engine (MPSSE)";
    capabilities_.target_ic = "FTDI FT2232H (LQFP-64)";
    capabilities_.voltage_domains = "5.00V USB VBUS Input, 1.80V - 3.30V Target Voltage Sense (VTREF)";
    capabilities_.supported_protocols = {
        "JTAG (IEEE 1149.1 / IEEE 1149.7)",
        "SWD (ARM Serial Wire Debug)",
        "SPI Master (up to 30 MHz)",
        "I2C Master (100 kHz / 400 kHz)",
        "CDC-ACM Virtual COM Port UART"
    };
    capabilities_.clock_frequencies = {
        "500 kHz (Low-speed recovery)",
        "1.0 MHz (Conservative debug)",
        "6.0 MHz (Standard J-Link speed)",
        "15.0 MHz (Fast debug)",
        "30.0 MHz (Peak MPSSE clock)"
    };
    capabilities_.connectors = {
        "USB Type-C Reversible Host Receptacle",
        "20-pin 0.1\" Standard JTAG Pin Header",
        "10-pin 0.05\" Micro-JTAG Target Header",
        "Target VREF Sense Probe"
    };
    capabilities_.flash_size_kb = 128; // EEPROM configuration
    capabilities_.ram_size_kb = 64;   // Internal FIFO buffers (4KB per channel)
    capabilities_.description =
        "Host-connected high-speed JTAG debug and telemetry bridge providing boundary scan, SWD, and UART "
        "instrumentation across heterogeneous microcontroller and FPGA multi-device JTAG chains.";
}

void JtagAdapter::generate_telemetry_sample(TelemetryData& out) {
    out.tx_packets += 36;
    out.rx_packets += 36;

    double jitter = std::sin(static_cast<double>(out.tx_packets) * 0.12) * 0.005;
    out.voltage_v = 3.302 + jitter; // Target sense VREF
    out.current_ma = 68.0 + std::cos(static_cast<double>(out.tx_packets) * 0.2) * 2.1;
    out.temperature_c = 33.0 + std::sin(static_cast<double>(out.rx_packets) * 0.03) * 0.4;
    out.is_simulated = true;
    out.simulation_label = "[SIMULATED HARDWARE]";
}

// ----------------------------------------------------------------------------
// Workbench Device Manager Implementation
// ----------------------------------------------------------------------------

EmbeddedWorkbenchManager::EmbeddedWorkbenchManager() {
    initialize_devices();
}

EmbeddedWorkbenchManager& EmbeddedWorkbenchManager::instance() {
    static EmbeddedWorkbenchManager instance;
    return instance;
}

void EmbeddedWorkbenchManager::initialize_devices() {
    devices_.clear();
    devices_.push_back(std::make_shared<McuAdapter>());
    devices_.push_back(std::make_shared<FpgaAdapter>());
    devices_.push_back(std::make_shared<JtagAdapter>());
}

std::vector<std::shared_ptr<EmbeddedDeviceBase>> EmbeddedWorkbenchManager::get_devices() const {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    return devices_;
}

std::shared_ptr<EmbeddedDeviceBase> EmbeddedWorkbenchManager::get_device(const std::string& id) const {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    for (const auto& dev : devices_) {
        if (dev->id() == id) {
            return dev;
        }
    }
    return nullptr;
}

bool EmbeddedWorkbenchManager::has_device(const std::string& id) const {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    for (const auto& dev : devices_) {
        if (dev->id() == id) {
            return true;
        }
    }
    return false;
}

void EmbeddedWorkbenchManager::reset_all() {
    std::lock_guard<std::mutex> lock(manager_mutex_);
    for (auto& dev : devices_) {
        dev->reset();
    }
}

// ----------------------------------------------------------------------------
// JSON Serialization Helpers
// ----------------------------------------------------------------------------

static std::string escape_json(const std::string& str) {
    std::string out;
    out.reserve(str.size() + 16);
    for (char c : str) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\b') out += "\\b";
        else if (c == '\f') out += "\\f";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}

std::string device_to_json(const EmbeddedDeviceBase& device) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(3);
    ss << "{\n";
    ss << "  \"id\": \"" << escape_json(device.id()) << "\",\n";
    ss << "  \"name\": \"" << escape_json(device.name()) << "\",\n";
    ss << "  \"serial_number\": \"" << escape_json(device.serial_number()) << "\",\n";
    ss << "  \"firmware_version\": \"" << escape_json(device.firmware_version()) << "\",\n";
    ss << "  \"device_type\": \"" << escape_json(device.type_string()) << "\",\n";
    ss << "  \"state\": \"" << escape_json(device.state_string()) << "\",\n";
    ss << "  \"active_fault\": \"" << escape_json(device.active_fault_string()) << "\",\n";
    ss << "  \"last_error\": \"" << escape_json(device.last_error()) << "\",\n";
    ss << "  \"is_simulated\": true,\n";
    ss << "  \"simulation_label\": \"[SIMULATED HARDWARE]\"\n";
    ss << "}";
    return ss.str();
}

std::string device_list_to_json(const std::vector<std::shared_ptr<EmbeddedDeviceBase>>& devices) {
    std::ostringstream ss;
    ss << "{\n";
    ss << "  \"status\": \"ok\",\n";
    ss << "  \"device_count\": " << devices.size() << ",\n";
    ss << "  \"is_simulated\": true,\n";
    ss << "  \"simulation_label\": \"[SIMULATED HARDWARE - MOCK ADAPTERS]\",\n";
    ss << "  \"devices\": [\n";
    for (size_t i = 0; i < devices.size(); ++i) {
        ss << "    " << device_to_json(*devices[i]);
        if (i + 1 < devices.size()) ss << ",";
        ss << "\n";
    }
    ss << "  ]\n";
    ss << "}";
    return ss.str();
}

std::string telemetry_to_json(const TelemetryData& t, const std::string& device_id) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(3);
    ss << "{\n";
    ss << "  \"status\": \"ok\",\n";
    ss << "  \"device_id\": \"" << escape_json(device_id) << "\",\n";
    ss << "  \"voltage_v\": " << t.voltage_v << ",\n";
    ss << "  \"current_ma\": " << t.current_ma << ",\n";
    ss << "  \"temperature_c\": " << t.temperature_c << ",\n";
    ss << "  \"tx_packets\": " << t.tx_packets << ",\n";
    ss << "  \"rx_packets\": " << t.rx_packets << ",\n";
    ss << "  \"error_count\": " << t.error_count << ",\n";
    ss << "  \"uptime_seconds\": " << t.uptime_seconds << ",\n";
    ss << "  \"link_status\": \"" << escape_json(t.link_status) << "\",\n";
    ss << "  \"is_simulated\": true,\n";
    ss << "  \"simulation_label\": \"[SIMULATED HARDWARE]\"\n";
    ss << "}";
    return ss.str();
}

std::string capabilities_to_json(const HardwareCapabilities& caps, const std::string& device_id) {
    std::ostringstream ss;
    ss << "{\n";
    ss << "  \"status\": \"ok\",\n";
    ss << "  \"device_id\": \"" << escape_json(device_id) << "\",\n";
    ss << "  \"architecture\": \"" << escape_json(caps.architecture) << "\",\n";
    ss << "  \"target_ic\": \"" << escape_json(caps.target_ic) << "\",\n";
    ss << "  \"voltage_domains\": \"" << escape_json(caps.voltage_domains) << "\",\n";
    ss << "  \"flash_size_kb\": " << caps.flash_size_kb << ",\n";
    ss << "  \"ram_size_kb\": " << caps.ram_size_kb << ",\n";
    ss << "  \"description\": \"" << escape_json(caps.description) << "\",\n";
    ss << "  \"is_simulated\": true,\n";
    ss << "  \"simulation_label\": \"[SIMULATED HARDWARE]\",\n";

    ss << "  \"supported_protocols\": [";
    for (size_t i = 0; i < caps.supported_protocols.size(); ++i) {
        ss << "\"" << escape_json(caps.supported_protocols[i]) << "\"";
        if (i + 1 < caps.supported_protocols.size()) ss << ", ";
    }
    ss << "],\n";

    ss << "  \"clock_frequencies\": [";
    for (size_t i = 0; i < caps.clock_frequencies.size(); ++i) {
        ss << "\"" << escape_json(caps.clock_frequencies[i]) << "\"";
        if (i + 1 < caps.clock_frequencies.size()) ss << ", ";
    }
    ss << "],\n";

    ss << "  \"connectors\": [";
    for (size_t i = 0; i < caps.connectors.size(); ++i) {
        ss << "\"" << escape_json(caps.connectors[i]) << "\"";
        if (i + 1 < caps.connectors.size()) ss << ", ";
    }
    ss << "]\n";
    ss << "}";
    return ss.str();
}

std::string get_workbench_specification_json() {
    std::ostringstream ss;
    ss << "{\n";
    ss << "  \"status\": \"ok\",\n";
    ss << "  \"is_simulated\": true,\n";
    ss << "  \"simulation_label\": \"[SIMULATED HARDWARE SPECIFICATION]\",\n";
    ss << "  \"workbench_name\": \"Modular Embedded Workbench (MCU + FPGA + JTAG)\",\n";
    ss << "  \"revision\": \"2026.1\",\n";
    ss << "  \"power_distribution\": {\n";
    ss << "    \"host_vbus\": \"5.0V +/- 5% (USB 2.0 / Type-C)\",\n";
    ss << "    \"mcu_vdd\": \"3.30V (via onboard LDO)\",\n";
    ss << "    \"fpga_vccaux_vcco\": \"1.80V (via synchronous buck regulator)\",\n";
    ss << "    \"fpga_vccint\": \"1.00V core (via synchronous buck regulator)\",\n";
    ss << "    \"grounding\": \"Unified solid star ground plane (0.0V reference across all boards)\"\n";
    ss << "  },\n";
    ss << "  \"level_shifter\": {\n";
    ss << "    \"ic\": \"Texas Instruments TXS0108E\",\n";
    ss << "    \"type\": \"8-bit bidirectional with auto-direction sensing\",\n";
    ss << "    \"domain_a\": \"3.3V (MCU & JTAG side)\",\n";
    ss << "    \"domain_b\": \"1.8V (FPGA Bank 14/15 side)\",\n";
    ss << "    \"bandwidth_mbps\": 110\n";
    ss << "  },\n";
    ss << "  \"jtag_chain\": {\n";
    ss << "    \"topology\": \"Single scan chain with optional bypass multiplexer\",\n";
    ss << "    \"order\": [\"JTAG Adapter (Master)\", \"FPGA (Position 1)\", \"MCU (Position 2)\", \"JTAG Adapter (TDO In)\"],\n";
    ss << "    \"pullup_resistors\": \"10k Ohm pull-ups on TMS and TDI; 100k Ohm pull-down on TCK\"\n";
    ss << "  }\n";
    ss << "}";
    return ss.str();
}

void register_embedded_routes(workbench::http::Server& server) {
    // 1. Discover all simulated devices: GET /api/embedded/devices
    server.Get("/api/embedded/devices", [](const workbench::http::Request& /*req*/, workbench::http::Response& res) {
        auto devices = EmbeddedWorkbenchManager::instance().get_devices();
        std::string json_body = device_list_to_json(devices);
        res.status = 200;
        res.set_content(json_body, "application/json");
    });

    // 2. Query individual device details & capabilities: GET /api/embedded/devices/{id}
    server.Get("/api/embedded/devices/{id}", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::string dev_id = req.get_param("id");
        auto dev = EmbeddedWorkbenchManager::instance().get_device(dev_id);
        if (!dev) {
            res.status = 404;
            res.set_content("{\"status\":\"error\",\"error\":\"Device not found with ID: " + dev_id + "\",\"is_simulated\":true,\"simulation_label\":\"[SIMULATED HARDWARE]\"}", "application/json");
            return;
        }

        auto caps = dev->get_capabilities();
        std::ostringstream ss;
        ss << "{\n";
        ss << "  \"status\": \"ok\",\n";
        ss << "  \"is_simulated\": true,\n";
        ss << "  \"simulation_label\": \"[SIMULATED HARDWARE]\",\n";
        ss << "  \"device\": " << device_to_json(*dev) << ",\n";
        ss << "  \"capabilities\": " << capabilities_to_json(caps, dev->id()) << "\n";
        ss << "}";
        res.status = 200;
        res.set_content(ss.str(), "application/json");
    });

    // 3. Connect device: POST /api/embedded/devices/{id}/connect
    server.Post("/api/embedded/devices/{id}/connect", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::string dev_id = req.get_param("id");
        auto dev = EmbeddedWorkbenchManager::instance().get_device(dev_id);
        if (!dev) {
            res.status = 404;
            res.set_content("{\"status\":\"error\",\"error\":\"Device not found with ID: " + dev_id + "\",\"is_simulated\":true,\"simulation_label\":\"[SIMULATED HARDWARE]\"}", "application/json");
            return;
        }

        ConnectParams params;
        if (!req.body.empty()) {
            if (req.body.front() != '{') {
                res.status = 400;
                res.set_content("{\"status\":\"error\",\"error\":\"Invalid JSON payload format\",\"is_simulated\":true,\"simulation_label\":\"[SIMULATED HARDWARE]\"}", "application/json");
                return;
            }
            if (req.body.find("\"simulate_timeout\": true") != std::string::npos ||
                req.body.find("\"simulate_timeout\":true") != std::string::npos) {
                params.simulate_timeout = true;
            }
            size_t clock_pos = req.body.find("\"clock_khz\":");
            if (clock_pos != std::string::npos) {
                try {
                    params.clock_frequency_khz = static_cast<uint32_t>(std::stoul(req.body.substr(clock_pos + 12)));
                } catch (...) {}
            }
            size_t baud_pos = req.body.find("\"baud_rate\":");
            if (baud_pos != std::string::npos) {
                try {
                    params.baud_rate = static_cast<uint32_t>(std::stoul(req.body.substr(baud_pos + 12)));
                } catch (...) {}
            }
        }

        bool ok = dev->connect(params);
        if (!ok) {
            res.status = 504; // Gateway Timeout / Hardware communication timeout
            std::ostringstream ss;
            ss << "{\n";
            ss << "  \"status\": \"error\",\n";
            ss << "  \"error\": \"" << dev->last_error() << "\",\n";
            ss << "  \"is_simulated\": true,\n";
            ss << "  \"simulation_label\": \"[SIMULATED HARDWARE]\",\n";
            ss << "  \"device\": " << device_to_json(*dev) << "\n";
            ss << "}";
            res.set_content(ss.str(), "application/json");
            return;
        }

        std::ostringstream ss;
        ss << "{\n";
        ss << "  \"status\": \"ok\",\n";
        ss << "  \"message\": \"Successfully connected to simulated device " << dev->name() << "\",\n";
        ss << "  \"is_simulated\": true,\n";
        ss << "  \"simulation_label\": \"[SIMULATED HARDWARE]\",\n";
        ss << "  \"device\": " << device_to_json(*dev) << "\n";
        ss << "}";
        res.status = 200;
        res.set_content(ss.str(), "application/json");
    });

    // 4. Disconnect device: POST /api/embedded/devices/{id}/disconnect
    server.Post("/api/embedded/devices/{id}/disconnect", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::string dev_id = req.get_param("id");
        auto dev = EmbeddedWorkbenchManager::instance().get_device(dev_id);
        if (!dev) {
            res.status = 404;
            res.set_content("{\"status\":\"error\",\"error\":\"Device not found with ID: " + dev_id + "\",\"is_simulated\":true,\"simulation_label\":\"[SIMULATED HARDWARE]\"}", "application/json");
            return;
        }

        dev->disconnect();
        std::ostringstream ss;
        ss << "{\n";
        ss << "  \"status\": \"ok\",\n";
        ss << "  \"message\": \"Successfully disconnected simulated device " << dev->name() << "\",\n";
        ss << "  \"is_simulated\": true,\n";
        ss << "  \"simulation_label\": \"[SIMULATED HARDWARE]\",\n";
        ss << "  \"device\": " << device_to_json(*dev) << "\n";
        ss << "}";
        res.status = 200;
        res.set_content(ss.str(), "application/json");
    });

    // 5. Query live simulated telemetry: GET /api/embedded/devices/{id}/telemetry
    server.Get("/api/embedded/devices/{id}/telemetry", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::string dev_id = req.get_param("id");
        auto dev = EmbeddedWorkbenchManager::instance().get_device(dev_id);
        if (!dev) {
            res.status = 404;
            res.set_content("{\"status\":\"error\",\"error\":\"Device not found with ID: " + dev_id + "\",\"is_simulated\":true,\"simulation_label\":\"[SIMULATED HARDWARE]\"}", "application/json");
            return;
        }

        auto telemetry = dev->get_telemetry();
        res.status = 200;
        res.set_content(telemetry_to_json(telemetry, dev->id()), "application/json");
    });

    // 6. Inject controlled hardware fault: POST /api/embedded/devices/{id}/fault
    server.Post("/api/embedded/devices/{id}/fault", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::string dev_id = req.get_param("id");
        auto dev = EmbeddedWorkbenchManager::instance().get_device(dev_id);
        if (!dev) {
            res.status = 404;
            res.set_content("{\"status\":\"error\",\"error\":\"Device not found with ID: " + dev_id + "\",\"is_simulated\":true,\"simulation_label\":\"[SIMULATED HARDWARE]\"}", "application/json");
            return;
        }

        FaultType fault = FaultType::CONNECTION_TIMEOUT;
        std::string msg = "";

        if (!req.body.empty()) {
            if (req.body.front() != '{') {
                res.status = 400;
                res.set_content("{\"status\":\"error\",\"error\":\"Invalid JSON request body\",\"is_simulated\":true,\"simulation_label\":\"[SIMULATED HARDWARE]\"}", "application/json");
                return;
            }
            if (req.body.find("\"fault_type\": \"crc\"") != std::string::npos ||
                req.body.find("\"fault_type\":\"crc\"") != std::string::npos) {
                fault = FaultType::CRC_COMMUNICATION_FAULT;
            } else if (req.body.find("\"fault_type\": \"undervoltage\"") != std::string::npos ||
                       req.body.find("\"fault_type\":\"undervoltage\"") != std::string::npos) {
                fault = FaultType::VOLTAGE_RAIL_FAULT;
            } else if (req.body.find("\"fault_type\": \"timeout\"") != std::string::npos ||
                       req.body.find("\"fault_type\":\"timeout\"") != std::string::npos) {
                fault = FaultType::CONNECTION_TIMEOUT;
            } else {
                res.status = 400;
                res.set_content("{\"status\":\"error\",\"error\":\"Unrecognized fault_type. Supported values: 'timeout', 'crc', 'undervoltage'\",\"is_simulated\":true,\"simulation_label\":\"[SIMULATED HARDWARE]\"}", "application/json");
                return;
            }

            size_t msg_pos = req.body.find("\"message\":");
            if (msg_pos != std::string::npos) {
                size_t q1 = req.body.find('"', msg_pos + 10);
                if (q1 != std::string::npos) {
                    size_t q2 = req.body.find('"', q1 + 1);
                    if (q2 != std::string::npos) {
                        msg = req.body.substr(q1 + 1, q2 - q1 - 1);
                    }
                }
            }
        }

        dev->inject_fault(fault, msg);
        std::ostringstream ss;
        ss << "{\n";
        ss << "  \"status\": \"ok\",\n";
        ss << "  \"message\": \"Fault successfully injected for testing: " << dev->active_fault_string() << "\",\n";
        ss << "  \"fault_type\": \"" << dev->active_fault_string() << "\",\n";
        ss << "  \"is_simulated\": true,\n";
        ss << "  \"simulation_label\": \"[SIMULATED HARDWARE]\",\n";
        ss << "  \"device\": " << device_to_json(*dev) << "\n";
        ss << "}";
        res.status = 200;
        res.set_content(ss.str(), "application/json");
    });

    // 7. Recover device from fault: POST /api/embedded/devices/{id}/recover
    server.Post("/api/embedded/devices/{id}/recover", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::string dev_id = req.get_param("id");
        auto dev = EmbeddedWorkbenchManager::instance().get_device(dev_id);
        if (!dev) {
            res.status = 404;
            res.set_content("{\"status\":\"error\",\"error\":\"Device not found with ID: " + dev_id + "\",\"is_simulated\":true,\"simulation_label\":\"[SIMULATED HARDWARE]\"}", "application/json");
            return;
        }

        dev->recover_fault();
        std::ostringstream ss;
        ss << "{\n";
        ss << "  \"status\": \"ok\",\n";
        ss << "  \"message\": \"Simulated device successfully recovered from fault\",\n";
        ss << "  \"is_simulated\": true,\n";
        ss << "  \"simulation_label\": \"[SIMULATED HARDWARE]\",\n";
        ss << "  \"device\": " << device_to_json(*dev) << "\n";
        ss << "}";
        res.status = 200;
        res.set_content(ss.str(), "application/json");
    });

    // 8. System specification & Block Diagram Metadata: GET /api/embedded/specification
    server.Get("/api/embedded/specification", [](const workbench::http::Request& /*req*/, workbench::http::Response& res) {
        res.status = 200;
        res.set_content(get_workbench_specification_json(), "application/json");
    });
}

} // namespace workbench::embedded
