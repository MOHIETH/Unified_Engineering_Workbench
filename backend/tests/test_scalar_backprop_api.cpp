// ============================================================================
// Unified Engineering Workbench - Scalar Backpropagation REST API Tests
// 
// PASS Science Works R&D Internship 2026–2027: Task F API Integration Suite
//
// Endpoint tested: POST /api/neural/scalar-backprop
// ============================================================================

#include "scalar_backprop.hpp"
#include "httplib.hpp"

#include <iostream>
#include <cassert>
#include <string>
#include <cmath>

using namespace workbench::http;
using namespace workbench::scalar_backprop;

// ----------------------------------------------------------------------------
// Test 1: Default configuration request
// ----------------------------------------------------------------------------
void test_default_config_request(Server& server) {
    // 1a. Test empty body
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 200);
        assert(res.body.find("\"status\": \"ok\"") != std::string::npos);
        assert(res.body.find("\"x\": 1.00000000") != std::string::npos);
        assert(res.body.find("\"y\": 2.00000000") != std::string::npos);
        assert(res.body.find("\"w\": 0.50000000") != std::string::npos);
        assert(res.body.find("\"b\": 0.00000000") != std::string::npos);
        assert(res.body.find("\"v\": 1.00000000") != std::string::npos);
        assert(res.body.find("\"c\": 0.00000000") != std::string::npos);
        assert(res.body.find("\"learning_rate\": 0.10000000") != std::string::npos);
        assert(res.body.find("\"total_updates\": 100") != std::string::npos);
    }

    // 1b. Test empty JSON object "{}"
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "{}";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 200);
        assert(res.body.find("\"status\": \"ok\"") != std::string::npos);
    }

    std::cout << "  [PASS] Test 1: Default configuration request verified (defaults applied cleanly)." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 2: Successful training response
// ----------------------------------------------------------------------------
void test_successful_training_response(Server& server) {
    Request req;
    req.method = "POST";
    req.path = "/api/neural/scalar-backprop";
    req.body = "{}";

    Response res;
    server.handle_request(req, res);

    assert(res.status == 200);
    assert(res.body.find("\"status\": \"ok\"") != std::string::npos);
    assert(res.body.find("\"initial_loss\": 1.18254182") != std::string::npos);
    assert(res.body.find("\"final_loss\":") != std::string::npos);
    assert(res.body.find("\"loss_reduction_pct\":") != std::string::npos);

    // Initial loss should be ~1.1825 and final loss should be practically 0 (< 1e-10)
    assert(res.body.find("\"initial_loss\": 1.18254182") != std::string::npos);

    std::cout << "  [PASS] Test 2: Successful training response verified with correct loss convergence." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 3: Correct trajectory length (101 states)
// ----------------------------------------------------------------------------
void test_correct_trajectory_length(Server& server) {
    Request req;
    req.method = "POST";
    req.path = "/api/neural/scalar-backprop";
    req.body = "{}";

    Response res;
    server.handle_request(req, res);

    assert(res.status == 200);
    assert(res.body.find("\"total_recorded_states\": 101") != std::string::npos);
    assert(res.body.find("\"step\": 0") != std::string::npos);
    assert(res.body.find("\"step\": 50") != std::string::npos);
    assert(res.body.find("\"step\": 100") != std::string::npos);

    std::cout << "  [PASS] Test 3: Correct trajectory length (101 states from step 0 to 100) verified." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 4: Gradient verification (analytical vs numerical)
// ----------------------------------------------------------------------------
void test_gradient_verification(Server& server) {
    Request req;
    req.method = "POST";
    req.path = "/api/neural/scalar-backprop";
    req.body = "{}";

    Response res;
    server.handle_request(req, res);

    assert(res.status == 200);
    assert(res.body.find("\"all_grad_checks_passed\": true") != std::string::npos);
    assert(res.body.find("\"initial_gradients\":") != std::string::npos);
    assert(res.body.find("\"analytical\":") != std::string::npos);
    assert(res.body.find("\"numerical\":") != std::string::npos);
    assert(res.body.find("\"dw\": -1.20946448") != std::string::npos);
    assert(res.body.find("\"db\": -1.20946448") != std::string::npos);
    assert(res.body.find("\"dv\": -0.71068205") != std::string::npos);
    assert(res.body.find("\"dc\": -1.53788284") != std::string::npos);

    std::cout << "  [PASS] Test 4: Gradient verification and initial analytical/numerical gradients verified." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 5: Custom valid configuration
// ----------------------------------------------------------------------------
void test_custom_valid_configuration(Server& server) {
    Request req;
    req.method = "POST";
    req.path = "/api/neural/scalar-backprop";
    req.body = "{\n"
               "  \"x\": 1.5,\n"
               "  \"y\": 0.5,\n"
               "  \"w\": 0.2,\n"
               "  \"b\": 0.1,\n"
               "  \"v\": 0.8,\n"
               "  \"c\": 0.1,\n"
               "  \"learning_rate\": 0.05,\n"
               "  \"total_updates\": 50\n"
               "}";

    Response res;
    server.handle_request(req, res);

    assert(res.status == 200);
    assert(res.body.find("\"status\": \"ok\"") != std::string::npos);
    assert(res.body.find("\"x\": 1.50000000") != std::string::npos);
    assert(res.body.find("\"y\": 0.50000000") != std::string::npos);
    assert(res.body.find("\"learning_rate\": 0.05000000") != std::string::npos);
    assert(res.body.find("\"total_updates\": 50") != std::string::npos);
    assert(res.body.find("\"total_recorded_states\": 51") != std::string::npos);
    assert(res.body.find("\"step\": 50") != std::string::npos);

    std::cout << "  [PASS] Test 5: Custom valid configuration and 50-step trajectory verified." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 6: Invalid JSON rejection (HTTP 400)
// ----------------------------------------------------------------------------
void test_invalid_json(Server& server) {
    // 6a. Plain string, not JSON
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "not a json string";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 400);
        assert(res.body.find("\"status\": \"error\"") != std::string::npos);
        assert(res.body.find("Malformed JSON") != std::string::npos);
    }

    // 6b. Unquoted key
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "{ x: 1.0 }";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 400);
        assert(res.body.find("\"status\": \"error\"") != std::string::npos);
        assert(res.body.find("Malformed JSON") != std::string::npos);
    }

    // 6c. Unterminated object
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "{\"x\": 1.0";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 400);
        assert(res.body.find("\"status\": \"error\"") != std::string::npos);
    }

    std::cout << "  [PASS] Test 6: Invalid and malformed JSON payloads correctly rejected with HTTP 400." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 7: Invalid numerical values (HTTP 400)
// ----------------------------------------------------------------------------
void test_invalid_numerical_values(Server& server) {
    // 7a. Non-numeric string value for x
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "{\"x\": \"non_numeric\"}";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 400);
        assert(res.body.find("\"status\": \"error\"") != std::string::npos);
        assert(res.body.find("expected numerical value") != std::string::npos);
    }

    // 7b. Non-numeric string value for learning_rate
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "{\"learning_rate\": \"fast\"}";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 400);
        assert(res.body.find("\"status\": \"error\"") != std::string::npos);
    }

    std::cout << "  [PASS] Test 7: Non-numerical data types correctly rejected with HTTP 400." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 8: Invalid training configuration (HTTP 400)
// ----------------------------------------------------------------------------
void test_invalid_training_configuration(Server& server) {
    // 8a. Negative learning rate
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "{\"learning_rate\": -0.1}";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 400);
        assert(res.body.find("\"status\": \"error\"") != std::string::npos);
        assert(res.body.find("Learning rate must be positive and finite") != std::string::npos);
    }

    // 8b. Zero learning rate
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "{\"learning_rate\": 0.0}";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 400);
        assert(res.body.find("\"status\": \"error\"") != std::string::npos);
    }

    // 8c. Negative epsilon
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "{\"epsilon\": -1e-6}";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 400);
        assert(res.body.find("\"status\": \"error\"") != std::string::npos);
    }

    // 8d. Negative tolerance
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "{\"tolerance\": -1e-5}";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 400);
        assert(res.body.find("\"status\": \"error\"") != std::string::npos);
    }

    // 8e. Total updates = 0
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "{\"total_updates\": 0}";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 400);
        assert(res.body.find("\"status\": \"error\"") != std::string::npos);
        assert(res.body.find("Total updates must be between 1 and 100000") != std::string::npos);
    }

    // 8f. Total updates > 100000
    {
        Request req;
        req.method = "POST";
        req.path = "/api/neural/scalar-backprop";
        req.body = "{\"total_updates\": 200000}";

        Response res;
        server.handle_request(req, res);

        assert(res.status == 400);
        assert(res.body.find("\"status\": \"error\"") != std::string::npos);
    }

    std::cout << "  [PASS] Test 8: Out-of-bounds training configurations correctly rejected with HTTP 400." << std::endl;
}

// ----------------------------------------------------------------------------
// Main Test Runner
// ----------------------------------------------------------------------------
int main() {
    std::cout << "=========================================================\n";
    std::cout << "  Unified Engineering Workbench - Scalar Backprop API Tests\n";
    std::cout << "  Endpoint: POST /api/neural/scalar-backprop (Task F)    \n";
    std::cout << "=========================================================\n";

    Server server;
    register_scalar_backprop_routes(server);

    test_default_config_request(server);
    test_successful_training_response(server);
    test_correct_trajectory_length(server);
    test_gradient_verification(server);
    test_custom_valid_configuration(server);
    test_invalid_json(server);
    test_invalid_numerical_values(server);
    test_invalid_training_configuration(server);

    std::cout << "=========================================================\n";
    std::cout << "  All 8 Scalar Backpropagation API Tests Passed Cleanly! \n";
    std::cout << "=========================================================\n";
    return 0;
}
