// ============================================================================
// Unified Engineering Workbench - Embedded Workbench Integration & Unit Tests (Task E)
//
// File: test_embedded_workbench.cpp
// Purpose: Comprehensive automated C++17 unit and REST API tests verifying:
//          PART 1: MOCK HARDWARE ADAPTER ENGINE (Tests 1–10)
//          1. Discovering all three devices (MCU, FPGA, JTAG).
//          2. Reading device capabilities (voltages, protocols, memory).
//          3. Connecting devices and verifying state transition.
//          4. Disconnecting devices cleanly.
//          5. Reading live simulated telemetry (V, mA, °C, packets).
//          6. Injecting a connection timeout failure.
//          7. Recovering from connection timeout back to healthy state.
//          8. Handling invalid device IDs gracefully.
//          9. Injecting and recovering secondary recoverable fault (CRC fault).
//          10. Verification of explicit simulation disclosure labelling.
//
//          PART 2: EMBEDDED REST API INTEGRATION (Tests 11–20)
//          11. GET /api/embedded/devices (Discovery list)
//          12. GET /api/embedded/devices/{id} (Capabilities & IC metadata)
//          13. POST /api/embedded/devices/{id}/connect (Normal connection)
//          14. POST /api/embedded/devices/{id}/disconnect (Clean disconnection)
//          15. GET /api/embedded/devices/{id}/telemetry (Live telemetry data)
//          16. POST /api/embedded/devices/{id}/fault (Controlled fault injection)
//          17. POST /api/embedded/devices/{id}/connect with timeout simulation (504 Timeout)
//          18. POST /api/embedded/devices/{id}/recover (Fault recovery back to CONNECTED)
//          19. Invalid device IDs (404) and Malformed request bodies (400)
//          20. GET /api/embedded/specification (Specification & simulation disclosure)
// ============================================================================

#include "embedded_workbench.hpp"
#include "httplib.hpp"

#include <iostream>
#include <cassert>
#include <string>
#include <vector>

using namespace workbench::embedded;
using namespace workbench::http;

// ============================================================================
// PART 1: MOCK HARDWARE ADAPTER ENGINE UNIT TESTS
// ============================================================================

// 1. Discovering all three devices
void test_device_discovery() {
    auto& mgr = EmbeddedWorkbenchManager::instance();
    mgr.reset_all();

    auto devices = mgr.get_devices();
    assert(devices.size() == 3);

    bool has_mcu = false;
    bool has_fpga = false;
    bool has_jtag = false;

    for (const auto& dev : devices) {
        assert(dev != nullptr);
        assert(!dev->id().empty());
        assert(!dev->name().empty());
        assert(!dev->serial_number().empty());
        assert(!dev->firmware_version().empty());
        assert(dev->is_simulated() == true);
        assert(dev->simulation_label() == "[SIMULATED HARDWARE]");

        if (dev->type() == DeviceType::MCU) has_mcu = true;
        if (dev->type() == DeviceType::FPGA) has_fpga = true;
        if (dev->type() == DeviceType::JTAG_ADAPTER) has_jtag = true;
    }

    assert(has_mcu && "MCU adapter must be present in discovery list");
    assert(has_fpga && "FPGA adapter must be present in discovery list");
    assert(has_jtag && "JTAG adapter must be present in discovery list");

    std::cout << "  [PASS] Test 1: All three embedded devices successfully discovered.\n";
}

// 2. Reading device capabilities
void test_device_capabilities() {
    auto& mgr = EmbeddedWorkbenchManager::instance();
    mgr.reset_all();

    auto mcu = mgr.get_device("mcu-stm32h7");
    assert(mcu != nullptr);
    auto mcu_caps = mcu->get_capabilities();
    assert(mcu_caps.target_ic.find("STM32H753") != std::string::npos);
    assert(mcu_caps.flash_size_kb == 2048);
    assert(!mcu_caps.supported_protocols.empty());
    assert(mcu_caps.is_simulated == true);

    auto fpga = mgr.get_device("fpga-artix7");
    assert(fpga != nullptr);
    auto fpga_caps = fpga->get_capabilities();
    assert(fpga_caps.target_ic.find("XC7A100T") != std::string::npos);
    assert(fpga_caps.ram_size_kb > 0);
    assert(fpga_caps.is_simulated == true);

    auto jtag = mgr.get_device("jtag-ft2232h");
    assert(jtag != nullptr);
    auto jtag_caps = jtag->get_capabilities();
    assert(jtag_caps.target_ic.find("FT2232H") != std::string::npos);
    assert(jtag_caps.is_simulated == true);

    std::string json = capabilities_to_json(mcu_caps, mcu->id());
    assert(json.find("\"status\": \"ok\"") != std::string::npos);
    assert(json.find("\"is_simulated\": true") != std::string::npos);
    assert(json.find("\"simulation_label\": \"[SIMULATED HARDWARE]\"") != std::string::npos);

    std::cout << "  [PASS] Test 2: Hardware capabilities successfully queried and validated.\n";
}

// 3. Connecting devices
void test_device_connect() {
    auto& mgr = EmbeddedWorkbenchManager::instance();
    mgr.reset_all();

    auto dev = mgr.get_device("mcu-stm32h7");
    assert(dev != nullptr);
    assert(dev->state() == ConnectionState::DISCONNECTED);

    ConnectParams params;
    params.clock_frequency_khz = 10000;
    params.baud_rate = 115200;
    params.simulate_timeout = false;

    bool ok = dev->connect(params);
    assert(ok == true);
    assert(dev->state() == ConnectionState::CONNECTED);
    assert(dev->state_string() == "CONNECTED");
    assert(dev->active_fault() == FaultType::NONE);
    assert(dev->last_error().empty());

    // Calling connect while already connected should return true idempotently
    assert(dev->connect(params) == true);

    std::cout << "  [PASS] Test 3: Device connection lifecycle verified.\n";
}

// 4. Disconnecting devices
void test_device_disconnect() {
    auto& mgr = EmbeddedWorkbenchManager::instance();
    mgr.reset_all();

    auto dev = mgr.get_device("fpga-artix7");
    assert(dev != nullptr);

    dev->connect();
    assert(dev->state() == ConnectionState::CONNECTED);

    bool ok = dev->disconnect();
    assert(ok == true);
    assert(dev->state() == ConnectionState::DISCONNECTED);
    assert(dev->state_string() == "DISCONNECTED");

    auto telemetry = dev->get_telemetry();
    assert(telemetry.link_status == "DOWN");
    assert(telemetry.voltage_v == 0.0);

    std::cout << "  [PASS] Test 4: Device disconnect and state cleanup verified.\n";
}

// 5. Reading telemetry
void test_device_telemetry() {
    auto& mgr = EmbeddedWorkbenchManager::instance();
    mgr.reset_all();

    auto dev = mgr.get_device("jtag-ft2232h");
    assert(dev != nullptr);
    dev->connect();

    auto t1 = dev->get_telemetry();
    assert(t1.is_simulated == true);
    assert(t1.simulation_label == "[SIMULATED HARDWARE]");
    assert(t1.link_status == "HEALTHY");
    assert(t1.voltage_v > 3.0 && t1.voltage_v < 3.6); // Nominal 3.3V
    assert(t1.current_ma > 50.0 && t1.current_ma < 150.0);
    assert(t1.temperature_c > 20.0 && t1.temperature_c < 60.0);
    assert(t1.tx_packets > 0);
    assert(t1.rx_packets > 0);

    // Reading telemetry again should update packet counters and maintain bounds
    auto t2 = dev->get_telemetry();
    assert(t2.tx_packets >= t1.tx_packets);
    assert(t2.rx_packets >= t1.rx_packets);

    std::string json = telemetry_to_json(t2, dev->id());
    assert(json.find("\"status\": \"ok\"") != std::string::npos);
    assert(json.find("\"voltage_v\"") != std::string::npos);
    assert(json.find("\"is_simulated\": true") != std::string::npos);

    std::cout << "  [PASS] Test 5: Simulated telemetry generation verified within physical bounds.\n";
}

// 6. Injecting a connection timeout
void test_connection_timeout_fault() {
    auto& mgr = EmbeddedWorkbenchManager::instance();
    mgr.reset_all();

    auto dev = mgr.get_device("mcu-stm32h7");
    assert(dev != nullptr);

    ConnectParams timeout_params;
    timeout_params.simulate_timeout = true;

    bool connected = dev->connect(timeout_params);
    assert(connected == false);
    assert(dev->state() == ConnectionState::FAULT_STATE);
    assert(dev->state_string() == "ERROR");
    assert(dev->active_fault() == FaultType::CONNECTION_TIMEOUT);
    assert(dev->active_fault_string() == "CONNECTION_TIMEOUT");
    assert(!dev->last_error().empty());
    assert(dev->last_error().find("TIMEOUT") != std::string::npos);

    auto t = dev->get_telemetry();
    assert(t.link_status == "TIMEOUT");
    assert(t.error_count > 0);

    std::cout << "  [PASS] Test 6: Connection timeout failure simulated and verified.\n";
}

// 7. Recovering from timeout
void test_timeout_recovery() {
    auto& mgr = EmbeddedWorkbenchManager::instance();
    mgr.reset_all();

    auto dev = mgr.get_device("mcu-stm32h7");
    assert(dev != nullptr);

    // Inject timeout
    ConnectParams timeout_params;
    timeout_params.simulate_timeout = true;
    dev->connect(timeout_params);
    assert(dev->state() == ConnectionState::FAULT_STATE);

    // Recover from fault
    bool recovered = dev->recover_fault();
    assert(recovered == true);
    assert(dev->state() == ConnectionState::CONNECTED);
    assert(dev->state_string() == "CONNECTED");
    assert(dev->active_fault() == FaultType::NONE);
    assert(dev->last_error().empty());

    auto t = dev->get_telemetry();
    assert(t.link_status == "HEALTHY");
    assert(t.voltage_v > 3.0);

    std::cout << "  [PASS] Test 7: Device fault recovery sequence verified.\n";
}

// 8. Handling invalid device IDs
void test_invalid_device_id() {
    auto& mgr = EmbeddedWorkbenchManager::instance();

    assert(mgr.has_device("mcu-stm32h7") == true);
    assert(mgr.has_device("nonexistent-device") == false);
    assert(mgr.has_device("") == false);

    auto invalid_dev = mgr.get_device("invalid-id-xyz");
    assert(invalid_dev == nullptr);

    std::cout << "  [PASS] Test 8: Invalid device ID handling verified.\n";
}

// 9. Secondary recoverable fault (CRC error)
void test_secondary_recoverable_fault() {
    auto& mgr = EmbeddedWorkbenchManager::instance();
    mgr.reset_all();

    auto dev = mgr.get_device("fpga-artix7");
    assert(dev != nullptr);
    dev->connect();
    assert(dev->state() == ConnectionState::CONNECTED);

    // Inject CRC communication fault
    dev->inject_fault(FaultType::CRC_COMMUNICATION_FAULT);
    assert(dev->state() == ConnectionState::FAULT_STATE);
    assert(dev->active_fault() == FaultType::CRC_COMMUNICATION_FAULT);
    assert(dev->last_error().find("CRC_FAULT") != std::string::npos);

    // Recover
    dev->recover_fault();
    assert(dev->state() == ConnectionState::CONNECTED);
    assert(dev->active_fault() == FaultType::NONE);
    assert(dev->last_error().empty());

    std::cout << "  [PASS] Test 9: Secondary recoverable fault (CRC error) and recovery verified.\n";
}

// 10. System specification JSON generator
void test_specification_metadata() {
    std::string spec_json = get_workbench_specification_json();
    assert(!spec_json.empty());
    assert(spec_json.find("\"status\": \"ok\"") != std::string::npos);
    assert(spec_json.find("\"is_simulated\": true") != std::string::npos);
    assert(spec_json.find("Texas Instruments TXS0108E") != std::string::npos);
    assert(spec_json.find("TXS0108E") != std::string::npos);
    assert(spec_json.find("JTAG Adapter") != std::string::npos);

    std::cout << "  [PASS] Test 10: Workbench specification metadata serialization verified.\n";
}

// ============================================================================
// PART 2: EMBEDDED REST API INTEGRATION TESTS
// ============================================================================

// 11. Endpoint: GET /api/embedded/devices
void test_api_get_devices(Server& server) {
    Request req;
    req.method = "GET";
    req.path = "/api/embedded/devices";

    Response res;
    server.handle_request(req, res);

    assert(res.status == 200);
    assert(res.body.find("\"status\": \"ok\"") != std::string::npos);
    assert(res.body.find("\"device_count\": 3") != std::string::npos);
    assert(res.body.find("mcu-stm32h7") != std::string::npos);
    assert(res.body.find("fpga-artix7") != std::string::npos);
    assert(res.body.find("jtag-ft2232h") != std::string::npos);
    assert(res.body.find("\"is_simulated\": true") != std::string::npos);
    assert(res.body.find("[SIMULATED HARDWARE") != std::string::npos);

    std::cout << "  [PASS] Test 11: GET /api/embedded/devices returned all 3 simulated devices.\n";
}

// 12. Endpoint: GET /api/embedded/devices/{id}
void test_api_get_device_details(Server& server) {
    Request req;
    req.method = "GET";
    req.path = "/api/embedded/devices/mcu-stm32h7";

    Response res;
    server.handle_request(req, res);

    assert(res.status == 200);
    assert(res.body.find("STM32H753ZI") != std::string::npos);
    assert(res.body.find("ARM Cortex-M7") != std::string::npos);
    assert(res.body.find("flash_size_kb\": 2048") != std::string::npos);
    assert(res.body.find("ram_size_kb\": 1024") != std::string::npos);
    assert(res.body.find("SWD") != std::string::npos);
    assert(res.body.find("\"is_simulated\": true") != std::string::npos);

    std::cout << "  [PASS] Test 12: GET /api/embedded/devices/{id} validated capabilities.\n";
}

// 13. Endpoint: POST /api/embedded/devices/{id}/connect
void test_api_post_connect(Server& server) {
    Request req;
    req.method = "POST";
    req.path = "/api/embedded/devices/fpga-artix7/connect";
    req.body = "{\"baud_rate\": 115200}";

    Response res;
    server.handle_request(req, res);

    assert(res.status == 200);
    assert(res.body.find("\"status\": \"ok\"") != std::string::npos);
    assert(res.body.find("\"state\": \"CONNECTED\"") != std::string::npos);
    assert(res.body.find("Successfully connected") != std::string::npos);

    std::cout << "  [PASS] Test 13: POST /api/embedded/devices/{id}/connect successfully connected.\n";
}

// 14. Endpoint: POST /api/embedded/devices/{id}/disconnect
void test_api_post_disconnect(Server& server) {
    Request req;
    req.method = "POST";
    req.path = "/api/embedded/devices/fpga-artix7/disconnect";

    Response res;
    server.handle_request(req, res);

    assert(res.status == 200);
    assert(res.body.find("\"status\": \"ok\"") != std::string::npos);
    assert(res.body.find("\"state\": \"DISCONNECTED\"") != std::string::npos);
    assert(res.body.find("Successfully disconnected") != std::string::npos);

    std::cout << "  [PASS] Test 14: POST /api/embedded/devices/{id}/disconnect successfully disconnected.\n";
}

// 15. Endpoint: GET /api/embedded/devices/{id}/telemetry
void test_api_get_telemetry(Server& server) {
    // Ensure device is connected first
    Request conn_req;
    conn_req.method = "POST";
    conn_req.path = "/api/embedded/devices/jtag-ft2232h/connect";
    Response conn_res;
    server.handle_request(conn_req, conn_res);
    assert(conn_res.status == 200);

    // Query live telemetry
    Request telem_req;
    telem_req.method = "GET";
    telem_req.path = "/api/embedded/devices/jtag-ft2232h/telemetry";

    Response telem_res;
    server.handle_request(telem_req, telem_res);

    assert(telem_res.status == 200);
    assert(telem_res.body.find("\"voltage_v\":") != std::string::npos);
    assert(telem_res.body.find("\"current_ma\":") != std::string::npos);
    assert(telem_res.body.find("\"temperature_c\":") != std::string::npos);
    assert(telem_res.body.find("\"link_status\": \"HEALTHY\"") != std::string::npos);
    assert(telem_res.body.find("\"is_simulated\": true") != std::string::npos);

    std::cout << "  [PASS] Test 15: GET /api/embedded/devices/{id}/telemetry returned live telemetry.\n";
}

// 16. Endpoint: POST /api/embedded/devices/{id}/fault
void test_api_post_fault(Server& server) {
    Request req;
    req.method = "POST";
    req.path = "/api/embedded/devices/fpga-artix7/fault";
    req.body = "{\"fault_type\": \"crc\", \"message\": \"Custom CRC mismatch detected\"}";

    Response res;
    server.handle_request(req, res);

    assert(res.status == 200);
    assert(res.body.find("\"status\": \"ok\"") != std::string::npos);
    assert(res.body.find("\"fault_type\": \"CRC_COMMUNICATION_FAULT\"") != std::string::npos);
    assert(res.body.find("\"state\": \"ERROR\"") != std::string::npos);

    std::cout << "  [PASS] Test 16: POST /api/embedded/devices/{id}/fault injected controlled fault.\n";
}

// 17. Endpoint: POST /api/embedded/devices/{id}/connect with timeout simulation
void test_api_connect_timeout(Server& server) {
    Request req;
    req.method = "POST";
    req.path = "/api/embedded/devices/mcu-stm32h7/connect";
    req.body = "{\"simulate_timeout\": true}";

    Response res;
    server.handle_request(req, res);

    assert(res.status == 504); // Gateway Timeout
    assert(res.body.find("\"status\": \"error\"") != std::string::npos);
    assert(res.body.find("\"state\": \"ERROR\"") != std::string::npos);
    assert(res.body.find("Simulated connection timeout") != std::string::npos ||
           res.body.find("TIMEOUT") != std::string::npos);
    assert(res.body.find("\"is_simulated\": true") != std::string::npos);

    std::cout << "  [PASS] Test 17: POST /api/embedded/devices/{id}/connect with timeout returned 504 Gateway Timeout.\n";
}

// 18. Endpoint: POST /api/embedded/devices/{id}/recover
void test_api_post_recover(Server& server) {
    Request req;
    req.method = "POST";
    req.path = "/api/embedded/devices/mcu-stm32h7/recover";

    Response res;
    server.handle_request(req, res);

    assert(res.status == 200);
    assert(res.body.find("\"status\": \"ok\"") != std::string::npos);
    assert(res.body.find("\"state\": \"CONNECTED\"") != std::string::npos);
    assert(res.body.find("\"active_fault\": \"NONE\"") != std::string::npos);

    std::cout << "  [PASS] Test 18: POST /api/embedded/devices/{id}/recover restored device to CONNECTED.\n";
}

// 19. Endpoint Error Handling: Invalid device ID & Malformed payload
void test_api_error_handling(Server& server) {
    // 19A. Invalid device ID GET
    Request req_invalid_get;
    req_invalid_get.method = "GET";
    req_invalid_get.path = "/api/embedded/devices/nonexistent-dev-999";
    Response res_invalid_get;
    server.handle_request(req_invalid_get, res_invalid_get);
    assert(res_invalid_get.status == 404);
    assert(res_invalid_get.body.find("Device not found with ID") != std::string::npos);

    // 19B. Invalid device ID POST
    Request req_invalid_post;
    req_invalid_post.method = "POST";
    req_invalid_post.path = "/api/embedded/devices/nonexistent-dev-999/connect";
    Response res_invalid_post;
    server.handle_request(req_invalid_post, res_invalid_post);
    assert(res_invalid_post.status == 404);

    // 19C. Malformed JSON body
    Request req_malformed;
    req_malformed.method = "POST";
    req_malformed.path = "/api/embedded/devices/mcu-stm32h7/connect";
    req_malformed.body = "not_valid_json";
    Response res_malformed;
    server.handle_request(req_malformed, res_malformed);
    assert(res_malformed.status == 400);

    // 19D. Unrecognized fault type
    Request req_bad_fault;
    req_bad_fault.method = "POST";
    req_bad_fault.path = "/api/embedded/devices/mcu-stm32h7/fault";
    req_bad_fault.body = "{\"fault_type\": \"nonexistent_fault\"}";
    Response res_bad_fault;
    server.handle_request(req_bad_fault, res_bad_fault);
    assert(res_bad_fault.status == 400);

    std::cout << "  [PASS] Test 19: Error handling properly returned 404 (Not Found) and 400 (Bad Request).\n";
}

// 20. Endpoint: GET /api/embedded/specification
void test_api_get_specification(Server& server) {
    Request req;
    req.method = "GET";
    req.path = "/api/embedded/specification";

    Response res;
    server.handle_request(req, res);

    assert(res.status == 200);
    assert(res.body.find("Modular Embedded Workbench") != std::string::npos);
    assert(res.body.find("TXS0108E") != std::string::npos);
    assert(res.body.find("power_distribution") != std::string::npos);
    assert(res.body.find("\"is_simulated\": true") != std::string::npos);
    assert(res.body.find("[SIMULATED HARDWARE") != std::string::npos);

    std::cout << "  [PASS] Test 20: GET /api/embedded/specification returned full system specs and simulation disclosure.\n";
}

// ============================================================================
// MAIN RUNNER
// ============================================================================

int main() {
    std::cout << "\n=======================================================\n";
    std::cout << "Running Embedded System Integration Unit Tests (Task E)\n";
    std::cout << "=======================================================\n\n";

    std::cout << "-- [PART 1: Mock Hardware Adapter Engine Tests] --\n";
    test_device_discovery();
    test_device_capabilities();
    test_device_connect();
    test_device_disconnect();
    test_device_telemetry();
    test_connection_timeout_fault();
    test_timeout_recovery();
    test_invalid_device_id();
    test_secondary_recoverable_fault();
    test_specification_metadata();

    std::cout << "\n-- [PART 2: Embedded REST API Integration Tests] --\n";
    Server server;
    register_embedded_routes(server);

    test_api_get_devices(server);
    test_api_get_device_details(server);
    test_api_post_connect(server);
    test_api_post_disconnect(server);
    test_api_get_telemetry(server);
    test_api_post_fault(server);
    test_api_connect_timeout(server);
    test_api_post_recover(server);
    test_api_error_handling(server);
    test_api_get_specification(server);

    std::cout << "\n=======================================================\n";
    std::cout << "All 20 Embedded Workbench & API Tests Passed (100%)!\n";
    std::cout << "=======================================================\n\n";

    return 0;
}
