// ============================================================================
// Unified Engineering Workbench - Neural Network Physics Surrogate Header
//
// Purpose: Declares a lightweight, standard C++17 Multilayer Perceptron (MLP)
//          inference engine designed to serve as a fast surrogate model for
//          thermal finite element simulations (Task F).
//
// Features:
//   - Configurable network architecture (input, hidden, output dimensions)
//   - Common activation functions (ReLU, LeakyReLU, Sigmoid, Linear)
//   - Strict input validation (dimension checks, NaN and Infinity rejection)
//   - Explicit weight and bias configuration and deterministic demo initialization
//   - Feature scaling and normalization pipeline for physical units (°C)
//   - High-resolution inference timing using std::chrono::steady_clock
//   - Transparent status tracking (explicitly flags untrained vs trained state)
// ============================================================================

#ifndef WORKBENCH_NEURAL_SURROGATE_HPP
#define WORKBENCH_NEURAL_SURROGATE_HPP

#include <string>
#include <vector>
#include <cstddef>
#include <cstdint>
#include <cmath>

namespace workbench {
namespace neural {

// Supported neuron activation functions
enum class ActivationFunction {
    ReLU,       // Rectified Linear Unit: f(x) = max(0, x)
    LeakyReLU,  // Leaky ReLU: f(x) = x > 0 ? x : 0.01 * x
    Sigmoid,    // Logistic Sigmoid: f(x) = 1 / (1 + exp(-x))
    Linear      // Identity function: f(x) = x
};

// Converts activation function enum to string representation
std::string activation_to_string(ActivationFunction act);

// Parses string into activation function enum
ActivationFunction string_to_activation(const std::string& name);

// Configuration for a single layer of neurons
struct LayerConfig {
    int input_dim = 0;                       // Number of inputs feeding this layer
    int output_dim = 0;                      // Number of neurons (outputs) in this layer
    ActivationFunction activation = ActivationFunction::ReLU;
};

// Weight matrix and bias vector for a single layer
struct LayerWeights {
    // weights[j][i] is the connection weight from input i to neuron j
    // Shape: [output_dim][input_dim]
    std::vector<std::vector<double>> weights;
    // biases[j] is the additive bias for neuron j
    // Shape: [output_dim]
    std::vector<double> biases;
};

// Normalization scaler for an individual physical feature
struct FeatureScaler {
    double min_val = 0.0;
    double max_val = 1.0;

    double normalize(double x) const {
        double range = max_val - min_val;
        if (std::abs(range) < 1.0e-9) return 0.0;
        return (x - min_val) / range;
    }

    double denormalize(double x_norm) const {
        double range = max_val - min_val;
        return x_norm * range + min_val;
    }
};

// Collection of input and output scalers for the entire model
struct DatasetScalers {
    std::vector<FeatureScaler> input_scalers;    // e.g. 4 scalers for [k, q, T_left, T_right]
    std::vector<FeatureScaler> output_scalers;   // e.g. 41 scalers for [T_0 ... T_40]
    bool is_valid = false;
};

// Overall architecture definition of the Multilayer Perceptron
struct ModelArchitecture {
    int input_dim = 0;                                           // e.g. 4 for (k, q, T_left, T_right)
    std::vector<int> hidden_dims;                                // e.g. {32, 32}
    int output_dim = 0;                                          // e.g. 41 for nodal temperatures
    ActivationFunction hidden_activation = ActivationFunction::ReLU;
    ActivationFunction output_activation = ActivationFunction::Linear;
};

// Result of an inference prediction forward pass
struct PredictionResult {
    bool success = false;
    std::string error_message;
    std::vector<double> output;             // Predicted output vector
    double inference_time_us = 0.0;         // Inference latency in microseconds
};

// Multilayer Perceptron Neural Network Surrogate Model
class NeuralSurrogate {
public:
    NeuralSurrogate();
    explicit NeuralSurrogate(const ModelArchitecture& arch);

    // Configures the model architecture
    bool configure(const ModelArchitecture& arch, std::string& error_msg);

    // Queries model architecture and layer information
    const ModelArchitecture& get_architecture() const;
    size_t get_num_layers() const;
    const std::vector<LayerConfig>& get_layer_configs() const;
    bool is_configured() const;

    // Weight and bias assignment
    bool set_layer_weights(size_t layer_idx,
                           const std::vector<std::vector<double>>& weights,
                           const std::vector<double>& biases,
                           std::string& error_msg);
    const LayerWeights& get_layer_weights(size_t layer_idx) const;

    // Deterministic pseudo-random initialization for architecture demonstration
    bool initialize_demo_weights(uint32_t seed = 42);

    // Executes a raw normalized forward propagation pass
    PredictionResult predict(const std::vector<double>& inputs) const;

    // Feature scalers management
    void set_scalers(const DatasetScalers& scalers);
    const DatasetScalers& get_scalers() const;
    bool has_scalers() const;

    // Executes prediction directly on unnormalized physical inputs [k, q, T_left, T_right]
    // and returns predicted nodal temperatures in degrees Celsius (°C)
    PredictionResult predict_physical(const std::vector<double>& physical_inputs) const;

    // Training status inspection and mutation
    bool is_trained() const;
    void set_trained(bool trained);
    std::string get_status_description() const;

    // Activation evaluation helper
    static double activate(double x, ActivationFunction act);

    // Creates the default surrogate architecture suitable for 1D Thermal FEM:
    // 4 inputs (k, q, T_left, T_right) -> [32, 32] hidden (LeakyReLU) -> 41 outputs (Linear)
    static ModelArchitecture create_default_thermal_architecture();

private:
    ModelArchitecture architecture_;
    std::vector<LayerConfig> layers_;
    std::vector<LayerWeights> weights_;
    DatasetScalers scalers_;
    bool is_configured_ = false;
    bool is_trained_ = false;
};

} // namespace neural
} // namespace workbench

#endif // WORKBENCH_NEURAL_SURROGATE_HPP
