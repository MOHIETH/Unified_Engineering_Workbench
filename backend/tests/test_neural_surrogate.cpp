// ============================================================================
// Unified Engineering Workbench - Neural Network Surrogate Unit Tests
//
// Purpose: Validates the Task F Multilayer Perceptron (MLP) inference engine:
//          - Layer architecture configuration & dimensions
//          - Hand-calculated analytical forward pass verification
//          - Individual activation function behavior (ReLU, LeakyReLU, Sigmoid, Linear)
//          - Input dimension mismatch rejection
//          - NaN, Infinity, and empty input handling
//          - Weight and bias matrix dimension and finite number checks
//          - Deterministic initialization and prediction repeatability
//          - Untrained status flags and descriptive metadata
//          - High-resolution inference timing measurement
// ============================================================================

#include "neural_surrogate.hpp"

#include <iostream>
#include <cassert>
#include <cmath>
#include <limits>
#include <vector>

using namespace workbench::neural;

// 1. Architecture configuration & layer dimension inspection
void test_architecture_configuration() {
    // Test 1a: Default thermal surrogate architecture (4 -> 32 -> 32 -> 41)
    auto arch = NeuralSurrogate::create_default_thermal_architecture();
    NeuralSurrogate surrogate(arch);

    assert(surrogate.is_configured());
    assert(surrogate.get_num_layers() == 3);

    const auto& layers = surrogate.get_layer_configs();
    assert(layers.size() == 3);

    // Layer 0: 4 inputs -> 32 hidden (ReLU)
    assert(layers[0].input_dim == 4);
    assert(layers[0].output_dim == 32);
    assert(layers[0].activation == ActivationFunction::ReLU);

    // Layer 1: 32 hidden -> 32 hidden (ReLU)
    assert(layers[1].input_dim == 32);
    assert(layers[1].output_dim == 32);
    assert(layers[1].activation == ActivationFunction::ReLU);

    // Layer 2: 32 hidden -> 41 outputs (Linear)
    assert(layers[2].input_dim == 32);
    assert(layers[2].output_dim == 41);
    assert(layers[2].activation == ActivationFunction::Linear);

    // Test 1b: Rejection of invalid architecture dimensions
    ModelArchitecture invalid_arch;
    invalid_arch.input_dim = 0; // Invalid
    invalid_arch.output_dim = 10;
    std::string err;
    assert(!surrogate.configure(invalid_arch, err));
    assert(!err.empty());

    std::cout << "  [PASS] Test 1: Architecture configuration and dimensions verified.\n";
}

// 2. Hand-calculated forward propagation test
void test_hand_calculated_forward_pass() {
    // 2 inputs -> 2 hidden (ReLU) -> 1 output (Linear)
    ModelArchitecture arch;
    arch.input_dim = 2;
    arch.hidden_dims = {2};
    arch.output_dim = 1;
    arch.hidden_activation = ActivationFunction::ReLU;
    arch.output_activation = ActivationFunction::Linear;

    NeuralSurrogate model(arch);
    std::string err;

    // Layer 0 weights (2x2) and biases (2)
    // W0 = [[1.5, -0.5],
    //       [0.0,  2.0]]
    // b0 = [0.5, -1.0]
    std::vector<std::vector<double>> W0 = {
        {1.5, -0.5},
        {0.0,  2.0}
    };
    std::vector<double> b0 = {0.5, -1.0};
    assert(model.set_layer_weights(0, W0, b0, err));

    // Layer 1 weights (1x2) and bias (1)
    // W1 = [[2.0, 1.0]]
    // b1 = [-3.0]
    std::vector<std::vector<double>> W1 = {
        {2.0, 1.0}
    };
    std::vector<double> b1 = {-3.0};
    assert(model.set_layer_weights(1, W1, b1, err));

    // Case A: Input [2.0, 3.0]
    // Layer 0 pre-activation:
    //   z0_0 = 1.5 * 2.0 + (-0.5) * 3.0 + 0.5 = 3.0 - 1.5 + 0.5 = 2.0
    //   z0_1 = 0.0 * 2.0 +   2.0  * 3.0 - 1.0 = 6.0 - 1.0 = 5.0
    // After ReLU:
    //   a0_0 = max(0, 2.0) = 2.0
    //   a0_1 = max(0, 5.0) = 5.0
    // Layer 1 pre-activation:
    //   z1_0 = 2.0 * 2.0 + 1.0 * 5.0 - 3.0 = 4.0 + 5.0 - 3.0 = 6.0
    // After Linear:
    //   output = 6.0
    auto res_a = model.predict({2.0, 3.0});
    assert(res_a.success);
    assert(res_a.output.size() == 1);
    assert(std::abs(res_a.output[0] - 6.0) < 1.0e-12);

    // Case B: Input [-2.0, 0.0] (tests ReLU negative clipping to zero)
    // Layer 0 pre-activation:
    //   z0_0 = 1.5 * (-2.0) + (-0.5) * 0.0 + 0.5 = -3.0 + 0.5 = -2.5 -> ReLU -> 0.0
    //   z0_1 = 0.0 * (-2.0) +   2.0  * 0.0 - 1.0 = -1.0         -> ReLU -> 0.0
    // Layer 1 pre-activation:
    //   z1_0 = 2.0 * 0.0 + 1.0 * 0.0 - 3.0 = -3.0
    // After Linear:
    //   output = -3.0
    auto res_b = model.predict({-2.0, 0.0});
    assert(res_b.success);
    assert(res_b.output.size() == 1);
    assert(std::abs(res_b.output[0] - (-3.0)) < 1.0e-12);

    std::cout << "  [PASS] Test 2: Hand-calculated forward propagation passed exactly.\n";
}

// 3. Activation functions verification
void test_activation_functions() {
    // ReLU
    assert(NeuralSurrogate::activate(5.0, ActivationFunction::ReLU) == 5.0);
    assert(NeuralSurrogate::activate(0.0, ActivationFunction::ReLU) == 0.0);
    assert(NeuralSurrogate::activate(-5.0, ActivationFunction::ReLU) == 0.0);

    // LeakyReLU
    assert(NeuralSurrogate::activate(2.0, ActivationFunction::LeakyReLU) == 2.0);
    assert(std::abs(NeuralSurrogate::activate(-2.0, ActivationFunction::LeakyReLU) - (-0.02)) < 1.0e-12);

    // Sigmoid
    assert(std::abs(NeuralSurrogate::activate(0.0, ActivationFunction::Sigmoid) - 0.5) < 1.0e-12);
    assert(NeuralSurrogate::activate(-100.0, ActivationFunction::Sigmoid) == 0.0); // Clamped
    assert(NeuralSurrogate::activate(100.0, ActivationFunction::Sigmoid) == 1.0);  // Clamped

    // Linear
    assert(NeuralSurrogate::activate(42.5, ActivationFunction::Linear) == 42.5);
    assert(NeuralSurrogate::activate(-42.5, ActivationFunction::Linear) == -42.5);

    std::cout << "  [PASS] Test 3: Activation function mathematics verified.\n";
}

// 4. Input dimension mismatch handling
void test_input_dimension_validation() {
    auto arch = NeuralSurrogate::create_default_thermal_architecture();
    NeuralSurrogate model(arch);
    model.initialize_demo_weights(42);

    // Expected: 4 inputs
    // Test empty
    auto res_empty = model.predict({});
    assert(!res_empty.success);
    assert(!res_empty.error_message.empty());

    // Test too few (3 inputs)
    auto res_too_few = model.predict({10.0, 10000.0, 100.0});
    assert(!res_too_few.success);
    assert(res_too_few.error_message.find("mismatch") != std::string::npos);

    // Test too many (5 inputs)
    auto res_too_many = model.predict({10.0, 10000.0, 100.0, 20.0, 5.0});
    assert(!res_too_many.success);
    assert(res_too_many.error_message.find("mismatch") != std::string::npos);

    std::cout << "  [PASS] Test 4: Input dimension mismatches properly caught and rejected.\n";
}

// 5. Rejection of NaN and Infinity input values
void test_nan_and_infinity_rejection() {
    auto arch = NeuralSurrogate::create_default_thermal_architecture();
    NeuralSurrogate model(arch);
    model.initialize_demo_weights(42);

    double nan_val = std::numeric_limits<double>::quiet_NaN();
    double inf_val = std::numeric_limits<double>::infinity();

    // Input containing NaN
    auto res_nan = model.predict({10.0, nan_val, 100.0, 20.0});
    assert(!res_nan.success);
    assert(res_nan.error_message.find("NaN or Infinity") != std::string::npos);

    // Input containing +Inf
    auto res_pos_inf = model.predict({10.0, 10000.0, inf_val, 20.0});
    assert(!res_pos_inf.success);
    assert(res_pos_inf.error_message.find("NaN or Infinity") != std::string::npos);

    // Input containing -Inf
    auto res_neg_inf = model.predict({-inf_val, 10000.0, 100.0, 20.0});
    assert(!res_neg_inf.success);
    assert(res_neg_inf.error_message.find("NaN or Infinity") != std::string::npos);

    std::cout << "  [PASS] Test 5: NaN and Infinity inputs reliably rejected.\n";
}

// 6. Weight matrix dimension and validity checks
void test_weight_validation() {
    ModelArchitecture arch;
    arch.input_dim = 2;
    arch.hidden_dims = {3};
    arch.output_dim = 1;
    NeuralSurrogate model(arch);

    std::string err;

    // Layer 0 expects 3x2 weights and 3 biases
    // Test wrong row count (2x2 instead of 3x2)
    std::vector<std::vector<double>> bad_rows = {{1.0, 2.0}, {3.0, 4.0}};
    std::vector<double> good_biases = {0.0, 0.0, 0.0};
    assert(!model.set_layer_weights(0, bad_rows, good_biases, err));

    // Test wrong column count (3x1 instead of 3x2)
    std::vector<std::vector<double>> bad_cols = {{1.0}, {2.0}, {3.0}};
    assert(!model.set_layer_weights(0, bad_cols, good_biases, err));

    // Test wrong bias count (2 instead of 3)
    std::vector<std::vector<double>> good_weights = {{1.0, 2.0}, {3.0, 4.0}, {5.0, 6.0}};
    std::vector<double> bad_biases = {0.0, 0.0};
    assert(!model.set_layer_weights(0, good_weights, bad_biases, err));

    // Test NaN in weights
    std::vector<std::vector<double>> nan_weights = {{1.0, std::numeric_limits<double>::quiet_NaN()}, {3.0, 4.0}, {5.0, 6.0}};
    assert(!model.set_layer_weights(0, nan_weights, good_biases, err));

    // Test out-of-bounds layer index
    assert(!model.set_layer_weights(5, good_weights, good_biases, err));

    std::cout << "  [PASS] Test 6: Weight and bias shape and value validation verified.\n";
}

// 7. Deterministic initialization, output dimension, and repeatability
void test_repeatability_and_output_dimension() {
    auto arch = NeuralSurrogate::create_default_thermal_architecture();
    NeuralSurrogate model(arch);

    // Initialize with fixed seed
    assert(model.initialize_demo_weights(42));

    std::vector<double> input = {10.0, 10000.0, 100.0, 20.0};

    auto res1 = model.predict(input);
    assert(res1.success);
    assert(res1.output.size() == 41);

    auto res2 = model.predict(input);
    assert(res2.success);
    assert(res2.output.size() == 41);

    // Check repeatability
    for (size_t i = 0; i < res1.output.size(); ++i) {
        assert(res1.output[i] == res2.output[i]);
        assert(!std::isnan(res1.output[i]));
        assert(!std::isinf(res1.output[i]));
    }

    // Verify inference timing is measured
    assert(res1.inference_time_us >= 0.0);

    std::cout << "  [PASS] Test 7: Deterministic initialization, 41-node output, and repeatable inference verified.\n";
}

// 8. Explicit untrained status verification
void test_untrained_status() {
    auto arch = NeuralSurrogate::create_default_thermal_architecture();
    NeuralSurrogate model(arch);

    // Brand new model must be marked untrained
    assert(!model.is_trained());
    assert(model.get_status_description().find("Untrained") != std::string::npos);

    // Even after initializing demo weights, it is explicitly flagged untrained
    model.initialize_demo_weights(12345);
    assert(!model.is_trained());
    assert(model.get_status_description().find("Untrained") != std::string::npos);

    // Explicitly toggle training flag
    model.set_trained(true);
    assert(model.is_trained());
    assert(model.get_status_description().find("Trained") != std::string::npos);

    std::cout << "  [PASS] Test 8: Transparent untrained/trained status metadata verified.\n";
}

int main() {
    std::cout << "====================================================\n";
    std::cout << "Unified Engineering Workbench - Neural Surrogate Tests\n";
    std::cout << "====================================================\n";

    test_architecture_configuration();
    test_hand_calculated_forward_pass();
    test_activation_functions();
    test_input_dimension_validation();
    test_nan_and_infinity_rejection();
    test_weight_validation();
    test_repeatability_and_output_dimension();
    test_untrained_status();

    std::cout << "====================================================\n";
    std::cout << "All Neural Surrogate unit tests passed successfully!\n";
    std::cout << "====================================================\n";
    return 0;
}
