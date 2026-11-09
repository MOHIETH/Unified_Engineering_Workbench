// ============================================================================
// Unified Engineering Workbench - Neural Network API Integration Tests
//
// Purpose: Validates:
//          - Model status before training (GET /api/neural/status)
//          - Prediction rejection before training (POST /api/neural/predict)
//          - JSON request parsing and validation for training and prediction
//          - Missing, negative, and invalid physical parameter handling
//          - Model training execution and status after training (POST /api/neural/train)
//          - Prediction output dimensions (41 nodes) and comparison against FEM
//          - Thread-safe manager concurrency and lifecycle repeatability
// ============================================================================

#include "neural_training.hpp"
#include "thermal_fem.hpp"

#include <iostream>
#include <cassert>
#include <string>
#include <vector>
#include <thread>

using namespace workbench::neural;

// 1. Status query before training
void test_status_before_training() {
    auto& mgr = NeuralModelManager::instance();
    mgr.reset();

    assert(!mgr.is_trained());
    assert(!mgr.is_training());
    assert(!mgr.has_metrics());

    std::string json = neural_status_response_to_json(mgr);
    assert(json.find("\"is_trained\": false") != std::string::npos);
    assert(json.find("\"has_metrics\": false") != std::string::npos);
    assert(json.find("Untrained") != std::string::npos);
    assert(json.find("\"conductivity\"") != std::string::npos);

    std::cout << "  [PASS] Test 1: Model status before training verified.\n";
}

// 2. Prediction rejection before training
void test_predict_before_training() {
    auto& mgr = NeuralModelManager::instance();
    mgr.reset();

    double lat = 0.0;
    std::string err;
    auto res = mgr.predict_physical({10.0, 10000.0, 100.0, 20.0}, lat, err);

    assert(!res.success);
    assert(!err.empty());
    assert(err.find("has not been trained yet") != std::string::npos);

    std::cout << "  [PASS] Test 2: Prediction correctly rejected before model training.\n";
}

// 3. Training JSON parsing and validation
void test_training_json_parsing() {
    TrainingConfig config;
    int train_count = 0;
    int val_count = 0;
    std::string err;

    // Empty or default JSON
    assert(parse_neural_train_json("{}", config, train_count, val_count, err));
    assert(config.epochs == 250);
    assert(train_count == 160);
    assert(val_count == 40);

    // Custom valid JSON
    std::string custom_json = "{\"epochs\": 100, \"batch_size\": 32, \"learning_rate\": 0.002, \"train_count\": 80, \"val_count\": 20, \"seed\": 99}";
    assert(parse_neural_train_json(custom_json, config, train_count, val_count, err));
    assert(config.epochs == 100);
    assert(config.batch_size == 32);
    assert(std::abs(config.learning_rate - 0.002) < 1.0e-9);
    assert(train_count == 80);
    assert(val_count == 20);
    assert(config.seed == 99);

    // Invalid epochs
    assert(!parse_neural_train_json("{\"epochs\": -5}", config, train_count, val_count, err));
    assert(!err.empty());

    // Invalid batch size
    assert(!parse_neural_train_json("{\"batch_size\": 0}", config, train_count, val_count, err));

    std::cout << "  [PASS] Test 3: Training JSON parsing and parameter validation verified.\n";
}

// 4. Prediction JSON parsing, parameter checking, and error reporting
void test_prediction_json_parsing() {
    workbench::thermal_fem::ThermalParameters params;
    std::string err;

    // Empty body rejection
    assert(!parse_neural_predict_json("", params, err));
    assert(!parse_neural_predict_json("{}", params, err));

    // Valid parameters
    std::string valid_json = "{\"conductivity\": 15.0, \"heat_generation\": 8000.0, \"t_left\": 120.0, \"t_right\": 30.0}";
    assert(parse_neural_predict_json(valid_json, params, err));
    assert(std::abs(params.conductivity - 15.0) < 1.0e-9);
    assert(std::abs(params.heat_generation - 8000.0) < 1.0e-9);
    assert(std::abs(params.t_left - 120.0) < 1.0e-9);
    assert(std::abs(params.t_right - 30.0) < 1.0e-9);

    // Missing required parameter (missing t_right)
    std::string missing_json = "{\"conductivity\": 15.0, \"heat_generation\": 8000.0, \"t_left\": 120.0}";
    assert(!parse_neural_predict_json(missing_json, params, err));
    assert(err.find("t_right") != std::string::npos);

    // Negative conductivity rejection
    std::string neg_k = "{\"conductivity\": -2.0, \"heat_generation\": 8000.0, \"t_left\": 120.0, \"t_right\": 30.0}";
    assert(!parse_neural_predict_json(neg_k, params, err));
    assert(err.find("conductivity") != std::string::npos);

    // Negative heat generation rejection
    std::string neg_q = "{\"conductivity\": 15.0, \"heat_generation\": -500.0, \"t_left\": 120.0, \"t_right\": 30.0}";
    assert(!parse_neural_predict_json(neg_q, params, err));
    assert(err.find("heat_generation") != std::string::npos);

    std::cout << "  [PASS] Test 4: Prediction JSON parsing and strict input validation verified.\n";
}

// 5. Training execution, status after training, and response formatting
void test_training_and_status_after_training() {
    auto& mgr = NeuralModelManager::instance();
    mgr.reset();

    TrainingConfig config;
    config.epochs = 50;
    config.seed = 42;
    int train_count = 40;
    int val_count = 10;

    TrainingHistory history;
    EvaluationMetrics metrics;
    std::string err;

    bool ok = mgr.train(config, train_count, val_count, history, metrics, err);
    assert(ok);
    assert(err.empty());
    assert(mgr.is_trained());
    assert(mgr.has_metrics());

    // Verify response serializer
    std::string train_resp = neural_train_response_to_json(history, metrics, train_count, val_count);
    assert(train_resp.find("\"status\": \"ok\"") != std::string::npos);
    assert(train_resp.find("\"model_ready\": true") != std::string::npos);
    assert(train_resp.find("\"mae_c\"") != std::string::npos);

    // Verify status serializer
    std::string status_resp = neural_status_response_to_json(mgr);
    assert(status_resp.find("\"is_trained\": true") != std::string::npos);
    assert(status_resp.find("\"has_metrics\": true") != std::string::npos);
    assert(status_resp.find("Trained") != std::string::npos);

    std::cout << "  [PASS] Test 5: Training execution and post-training status verified.\n";
}

// 6. Prediction output dimension (41 nodes) and comparison against FEM
void test_prediction_output_and_fem_comparison() {
    auto& mgr = NeuralModelManager::instance();
    assert(mgr.is_trained());

    workbench::thermal_fem::ThermalParameters params;
    params.conductivity = 10.0;
    params.heat_generation = 10000.0;
    params.t_left = 100.0;
    params.t_right = 20.0;
    params.elements = 40;

    double neural_lat = 0.0;
    std::string err;
    auto pred = mgr.predict_physical(
        {params.conductivity, params.heat_generation, params.t_left, params.t_right},
        neural_lat,
        err
    );

    assert(pred.success);
    assert(pred.output.size() == 41);
    assert(neural_lat >= 0.0);

    // Solve with FEM
    auto fem_sol = workbench::thermal_fem::solve_1d_fem(params, 40);
    assert(fem_sol.nodes.size() == 41);

    // Format prediction response
    std::string pred_json = neural_predict_response_to_json(params, pred.output, fem_sol, neural_lat, 200.0);
    assert(pred_json.find("\"status\": \"ok\"") != std::string::npos);
    assert(pred_json.find("\"node_count\": 41") != std::string::npos);
    assert(pred_json.find("\"neural_temperatures\"") != std::string::npos);
    assert(pred_json.find("\"fem_temperatures\"") != std::string::npos);
    assert(pred_json.find("\"absolute_errors_c\"") != std::string::npos);
    assert(pred_json.find("\"speedup_ratio\"") != std::string::npos);

    std::cout << "  [PASS] Test 6: 41-node prediction dimensions and FEM comparison verified.\n";
}

// 7. Concurrent thread safety of NeuralModelManager
void test_thread_safety() {
    auto& mgr = NeuralModelManager::instance();
    assert(mgr.is_trained());

    std::vector<std::thread> workers;
    for (int t = 0; t < 8; ++t) {
        workers.emplace_back([&mgr, t]() {
            for (int iter = 0; iter < 20; ++iter) {
                assert(mgr.is_trained());
                double lat = 0.0;
                std::string err;
                double k = 10.0 + static_cast<double>(t);
                auto res = mgr.predict_physical({k, 10000.0, 100.0, 20.0}, lat, err);
                assert(res.success);
                assert(res.output.size() == 41);
            }
        });
    }

    for (auto& w : workers) {
        w.join();
    }

    std::cout << "  [PASS] Test 7: Multi-threaded concurrent prediction thread safety verified.\n";
}

int main() {
    std::cout << "====================================================\n";
    std::cout << "Unified Engineering Workbench - Neural API Tests\n";
    std::cout << "====================================================\n";

    test_status_before_training();
    test_predict_before_training();
    test_training_json_parsing();
    test_prediction_json_parsing();
    test_training_and_status_after_training();
    test_prediction_output_and_fem_comparison();
    test_thread_safety();

    std::cout << "====================================================\n";
    std::cout << "All Neural API unit tests passed successfully!\n";
    std::cout << "====================================================\n";
    return 0;
}
