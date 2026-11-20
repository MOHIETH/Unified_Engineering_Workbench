// ============================================================================
// Unified Engineering Workbench - Scalar Backpropagation Module Header
// 
// PASS Science Works R&D Internship 2026–2027: Task F
// 
// Mathematical Specification:
//   Inputs:             x = 1.0, y = 2.0
//   Initial parameters: w = 0.5, b = 0.0, v = 1.0, c = 0.0
//   Learning rate:      eta = 0.1
//   Finite-diff step:   epsilon = 1.0e-6
// 
// Forward Pass:
//   z = w * x + b
//   h = tanh(z)
//   y_predicted = v * h + c
//   L = 0.5 * (y_predicted - y)^2
// 
// Analytical Gradients:
//   dL/dy_predicted = y_predicted - y
//   dL/dc = y_predicted - y
//   dL/dv = (y_predicted - y) * h
//   dL/dz = (y_predicted - y) * v * (1 - h^2)
//   dL/dw = dL/dz * x
//   dL/db = dL/dz
// 
// Simultaneous Update Rule:
//   theta_{t+1} = theta_t - eta * (dL/d_theta)
//   (All four gradients are calculated on original parameters before updating)
// ============================================================================

#ifndef WORKBENCH_SCALAR_BACKPROP_HPP
#define WORKBENCH_SCALAR_BACKPROP_HPP

#include <string>
#include <vector>
#include <cmath>

namespace workbench {
namespace scalar_backprop {

// Model configuration & hyper-parameters
struct ModelConfig {
    double x = 1.0;                  // Fixed training input
    double y = 2.0;                  // Target output
    double initial_w = 0.5;          // Initial weight w
    double initial_b = 0.0;          // Initial bias b
    double initial_v = 1.0;          // Initial weight v
    double initial_c = 0.0;          // Initial bias c
    double learning_rate = 0.1;      // Learning rate eta
    double epsilon = 1.0e-6;         // Central finite difference perturbation
    double grad_tolerance = 1.0e-5;  // Maximum allowed absolute gradient error
    int total_updates = 100;         // Number of gradient descent updates
};

// Model parameters: w, b, v, c
struct Parameters {
    double w = 0.5;
    double b = 0.0;
    double v = 1.0;
    double c = 0.0;
};

// Forward pass intermediate and output values
struct ForwardOutput {
    double z = 0.0;                  // Pre-activation: z = w*x + b
    double h = 0.0;                  // Hidden activation: h = tanh(z)
    double y_predicted = 0.0;        // Model prediction: y_pred = v*h + c
    double loss = 0.0;               // Squared error loss: L = 0.5 * (y_pred - y)^2
};

// Gradients of Loss with respect to model parameters
struct Gradients {
    double dw = 0.0;                 // dL/dw
    double db = 0.0;                 // dL/db
    double dv = 0.0;                 // dL/dv
    double dc = 0.0;                 // dL/dc
};

// Finite difference verification result for a single step
struct GradientCheck {
    Gradients analytical;            // Exact chain-rule gradients
    Gradients numerical;             // Central finite-difference gradients
    Gradients abs_error;             // |analytical - numerical|
    double max_abs_error = 0.0;      // max(abs_error(w,b,v,c))
    bool passed = false;             // max_abs_error <= tolerance
};

// A single recorded state in the training trajectory
struct TrajectoryEntry {
    int step = 0;                    // Update step index (0 = initial, 1..100)
    Parameters params;               // Parameter values at this step
    ForwardOutput forward;           // Forward pass values (z, h, y_predicted, loss)
    GradientCheck grad_check;        // Analytical vs numerical gradient check
};

// Complete simulation and training trajectory result
struct TrainingResult {
    bool success = false;
    std::string error_message;
    ModelConfig config;
    double initial_loss = 0.0;
    double final_loss = 0.0;
    double max_gradient_error = 0.0;
    bool all_grad_checks_passed = false;
    std::vector<TrajectoryEntry> trajectory; // 101 entries for 100 updates
};

// 1. Forward propagation
ForwardOutput forward_propagation(double x, double y, const Parameters& params);

// 2. Analytical gradient calculation via chain rule
Gradients compute_analytical_gradients(double x, double y, const Parameters& params, const ForwardOutput& fwd);

// 3. Central finite-difference numerical gradient calculation
Gradients compute_numerical_gradients(double x, double y, const Parameters& params, double epsilon);

// 4. Gradient verification: checks analytical against central finite differences
GradientCheck verify_gradients(double x, double y, const Parameters& params, double epsilon, double tolerance);

// 5. Simultaneous gradient descent step: computes all 4 gradients on original params, then updates
Parameters perform_simultaneous_update(const Parameters& current, const Gradients& grads, double learning_rate);

// 6. Complete training routine: runs 100 updates and records 101 trajectory states
TrainingResult train_model(const ModelConfig& config = ModelConfig{});

// 7. JSON serialization for REST API / data export
std::string training_result_to_json(const TrainingResult& result);

// 8. Model configuration validation (returns empty string if valid, error message if invalid)
std::string validate_config(const ModelConfig& config);

// 9. JSON request parser with strict validation and assignment defaults
bool parse_config_json(const std::string& json_str, ModelConfig& out_config, std::string& out_error);

} // namespace scalar_backprop
} // namespace workbench

// Forward declaration for HTTP server
namespace workbench {
namespace http {
class Server;
}

namespace scalar_backprop {

// 10. Register Task F REST API routes with the HTTP server
void register_scalar_backprop_routes(workbench::http::Server& server);

} // namespace scalar_backprop
} // namespace workbench

#endif // WORKBENCH_SCALAR_BACKPROP_HPP
