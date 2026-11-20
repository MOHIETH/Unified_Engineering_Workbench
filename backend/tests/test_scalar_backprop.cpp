// ============================================================================
// Unified Engineering Workbench - Scalar Backpropagation Unit Tests
// 
// PASS Science Works R&D Internship 2026–2027: Task F Unit Test Suite
// ============================================================================

#include "scalar_backprop.hpp"

#include <iostream>
#include <cassert>
#include <cmath>
#include <iomanip>
#include <vector>

using namespace workbench::scalar_backprop;

// ----------------------------------------------------------------------------
// Test 1: Initial forward-pass calculation
// ----------------------------------------------------------------------------
void test_initial_forward_pass() {
    double x = 1.0;
    double y = 2.0;
    Parameters p{0.5, 0.0, 1.0, 0.0}; // w=0.5, b=0, v=1, c=0

    ForwardOutput fwd = forward_propagation(x, y, p);

    // Theoretical values:
    // z = 0.5 * 1.0 + 0.0 = 0.5
    // h = tanh(0.5) = 0.46211715726...
    // y_pred = 1.0 * h + 0.0 = 0.46211715726...
    // diff = y_pred - y = 0.46211715726 - 2.0 = -1.53788284274...
    // Loss = 0.5 * (-1.53788284274)^2 = 1.18254181897...
    double expected_z = 0.5;
    double expected_h = std::tanh(0.5);
    double expected_ypred = expected_h;
    double expected_loss = 0.5 * std::pow(expected_ypred - 2.0, 2);

    assert(std::abs(fwd.z - expected_z) < 1.0e-12);
    assert(std::abs(fwd.h - expected_h) < 1.0e-12);
    assert(std::abs(fwd.y_predicted - expected_ypred) < 1.0e-12);
    assert(std::abs(fwd.loss - expected_loss) < 1.0e-12);

    std::cout << "  [PASS] Test 1: Initial forward-pass calculation verified (z="
              << fwd.z << ", h=" << fwd.h << ", y_pred=" << fwd.y_predicted
              << ", loss=" << fwd.loss << ")." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 2: Analytical gradient calculation
// ----------------------------------------------------------------------------
void test_analytical_gradients() {
    double x = 1.0;
    double y = 2.0;
    Parameters p{0.5, 0.0, 1.0, 0.0};
    ForwardOutput fwd = forward_propagation(x, y, p);
    Gradients g = compute_analytical_gradients(x, y, p, fwd);

    // Theoretical analytical gradients:
    // dL/dy_pred = y_pred - y = -1.53788284274...
    // dL/dc = dL/dy_pred = -1.53788284274...
    // dL/dv = dL/dy_pred * h = -1.53788284274 * tanh(0.5) = -0.71068188167...
    // dh/dz = 1 - tanh^2(0.5) = 0.78644773296...
    // dL/dz = dL/dy_pred * v * dh/dz = -1.53788284274 * 1.0 * (1 - tanh^2(0.5)) = -1.20946445585...
    // dL/dw = dL/dz * x = -1.20946445585...
    // dL/db = dL/dz = -1.20946445585...
    double diff = fwd.y_predicted - y;
    double expected_dc = diff;
    double expected_dv = diff * fwd.h;
    double expected_dL_dz = diff * p.v * (1.0 - fwd.h * fwd.h);
    double expected_dw = expected_dL_dz * x;
    double expected_db = expected_dL_dz;

    assert(std::abs(g.dw - expected_dw) < 1.0e-12);
    assert(std::abs(g.db - expected_db) < 1.0e-12);
    assert(std::abs(g.dv - expected_dv) < 1.0e-12);
    assert(std::abs(g.dc - expected_dc) < 1.0e-12);

    std::cout << "  [PASS] Test 2: Analytical gradients match exact chain-rule derivations (dw="
              << g.dw << ", db=" << g.db << ", dv=" << g.dv << ", dc=" << g.dc << ")." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 3: Numerical gradient calculation
// ----------------------------------------------------------------------------
void test_numerical_gradients() {
    double x = 1.0;
    double y = 2.0;
    Parameters p{0.5, 0.0, 1.0, 0.0};
    double eps = 1.0e-6;

    Gradients num = compute_numerical_gradients(x, y, p, eps);

    assert(std::isfinite(num.dw));
    assert(std::isfinite(num.db));
    assert(std::isfinite(num.dv));
    assert(std::isfinite(num.dc));

    // Sign checks: Since prediction (0.46) is below target (2.0),
    // increasing any parameter increases prediction and reduces loss (negative gradient).
    assert(num.dw < 0.0);
    assert(num.db < 0.0);
    assert(num.dv < 0.0);
    assert(num.dc < 0.0);

    std::cout << "  [PASS] Test 3: Central finite-difference gradients computed cleanly (num_dw="
              << num.dw << ", num_db=" << num.db << ", num_dv=" << num.dv
              << ", num_dc=" << num.dc << ")." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 4: Analytical versus numerical gradient agreement (<= 1e-5)
// ----------------------------------------------------------------------------
void test_gradient_agreement() {
    double x = 1.0;
    double y = 2.0;
    Parameters p{0.5, 0.0, 1.0, 0.0};
    double eps = 1.0e-6;
    double tol = 1.0e-5;

    GradientCheck check = verify_gradients(x, y, p, eps, tol);

    assert(check.passed);
    assert(check.abs_error.dw <= tol);
    assert(check.abs_error.db <= tol);
    assert(check.abs_error.dv <= tol);
    assert(check.abs_error.dc <= tol);
    assert(check.max_abs_error <= tol);

    // In double precision with eps=1e-6, error should be O(eps^2) approx 1e-11 to 1e-12
    assert(check.max_abs_error < 1.0e-8);

    std::cout << "  [PASS] Test 4: Gradient agreement verified (max error = "
              << std::scientific << check.max_abs_error
              << " <= tolerance " << tol << ")." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 5: Simultaneous parameter update
// ----------------------------------------------------------------------------
void test_simultaneous_update() {
    Parameters current{0.5, 0.0, 1.0, 0.0};
    Gradients grads{-1.20946445585, -1.20946445585, -0.71068188167, -1.53788284274};
    double lr = 0.1;

    Parameters next = perform_simultaneous_update(current, grads, lr);

    // All parameters must update simultaneously using the original values
    double expected_w = 0.5 - (0.1 * -1.20946445585);
    double expected_b = 0.0 - (0.1 * -1.20946445585);
    double expected_v = 1.0 - (0.1 * -0.71068188167);
    double expected_c = 0.0 - (0.1 * -1.53788284274);

    assert(std::abs(next.w - expected_w) < 1.0e-11);
    assert(std::abs(next.b - expected_b) < 1.0e-11);
    assert(std::abs(next.v - expected_v) < 1.0e-11);
    assert(std::abs(next.c - expected_c) < 1.0e-11);

    std::cout << "  [PASS] Test 5: Simultaneous parameter update verified without sequential parameter contamination." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 6: Correct initial parameter values
// ----------------------------------------------------------------------------
void test_initial_parameter_values() {
    ModelConfig cfg;
    assert(cfg.x == 1.0);
    assert(cfg.y == 2.0);
    assert(cfg.initial_w == 0.5);
    assert(cfg.initial_b == 0.0);
    assert(cfg.initial_v == 1.0);
    assert(cfg.initial_c == 0.0);
    assert(cfg.learning_rate == 0.1);
    assert(cfg.epsilon == 1.0e-6);
    assert(cfg.grad_tolerance == 1.0e-5);
    assert(cfg.total_updates == 100);

    TrainingResult res = train_model(cfg);
    assert(res.success);
    assert(!res.trajectory.empty());

    const auto& init_entry = res.trajectory.front();
    assert(init_entry.step == 0);
    assert(init_entry.params.w == 0.5);
    assert(init_entry.params.b == 0.0);
    assert(init_entry.params.v == 1.0);
    assert(init_entry.params.c == 0.0);

    std::cout << "  [PASS] Test 6: Initial configuration and initial state parameter values verified." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 7: Loss reduction after training
// ----------------------------------------------------------------------------
void test_loss_reduction() {
    ModelConfig cfg;
    TrainingResult res = train_model(cfg);

    assert(res.success);
    assert(res.initial_loss > 1.0); // Initial loss is ~1.1825
    assert(res.final_loss < res.initial_loss);

    // Over 100 steps with lr=0.1, loss drops from ~1.1825 to < 0.01 (> 99% reduction)
    assert(res.final_loss < 0.01);
    double reduction_pct = (1.0 - (res.final_loss / res.initial_loss)) * 100.0;
    assert(reduction_pct > 99.0);

    // Verify monotonic or near-monotonic decrease throughout training
    assert(res.trajectory[10].forward.loss < res.trajectory[0].forward.loss);
    assert(res.trajectory[50].forward.loss < res.trajectory[10].forward.loss);
    assert(res.trajectory[100].forward.loss < res.trajectory[50].forward.loss);

    std::cout << "  [PASS] Test 7: Significant loss reduction verified (initial="
              << res.initial_loss << " -> final=" << res.final_loss
              << ", reduction=" << std::fixed << std::setprecision(2)
              << reduction_pct << "%)." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 8: Exactly 100 training updates and 101 recorded states
// ----------------------------------------------------------------------------
void test_trajectory_length_and_checks() {
    ModelConfig cfg;
    cfg.total_updates = 100;
    TrainingResult res = train_model(cfg);

    assert(res.success);
    // Trajectory must have exactly total_updates + 1 = 101 entries (step 0 through 100)
    assert(res.trajectory.size() == 101);

    for (size_t i = 0; i <= 100; ++i) {
        assert(res.trajectory[i].step == static_cast<int>(i));
        // Verify every step satisfied the gradient check tolerance <= 1e-5
        assert(res.trajectory[i].grad_check.passed);
        assert(res.trajectory[i].grad_check.max_abs_error <= cfg.grad_tolerance);
    }

    assert(res.all_grad_checks_passed);
    assert(res.max_gradient_error <= cfg.grad_tolerance);

    std::cout << "  [PASS] Test 8: Exactly 100 training updates and 101 recorded states verified with 100% gradient check compliance." << std::endl;
}

// ----------------------------------------------------------------------------
// Test 9: Parameter validation and JSON serialization
// ----------------------------------------------------------------------------
void test_validation_and_json() {
    ModelConfig bad_cfg;
    bad_cfg.learning_rate = -0.5;
    TrainingResult bad_res = train_model(bad_cfg);
    assert(!bad_res.success);
    assert(!bad_res.error_message.empty());

    ModelConfig cfg;
    TrainingResult res = train_model(cfg);
    std::string json = training_result_to_json(res);
    assert(json.find("\"status\": \"ok\"") != std::string::npos);
    assert(json.find("\"initial_loss\":") != std::string::npos);
    assert(json.find("\"trajectory\": [") != std::string::npos);
    assert(json.find("\"step\": 100") != std::string::npos);

    std::cout << "  [PASS] Test 9: Parameter boundary validation and JSON serialization verified." << std::endl;
}

// ----------------------------------------------------------------------------
// Main Test Runner
// ----------------------------------------------------------------------------
int main() {
    std::cout << "=========================================================\n";
    std::cout << "  Unified Engineering Workbench - Scalar Backprop Tests  \n";
    std::cout << "  PASS Science Works R&D Internship 2026-2027: Task F    \n";
    std::cout << "=========================================================\n";

    test_initial_forward_pass();
    test_analytical_gradients();
    test_numerical_gradients();
    test_gradient_agreement();
    test_simultaneous_update();
    test_initial_parameter_values();
    test_loss_reduction();
    test_trajectory_length_and_checks();
    test_validation_and_json();

    std::cout << "=========================================================\n";
    std::cout << "  All 9 Scalar Backpropagation Tests Passed Successfully!\n";
    std::cout << "=========================================================\n";
    return 0;
}
