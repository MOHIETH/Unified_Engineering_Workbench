// ============================================================================
// Unified Engineering Workbench - Neural Network Physics Surrogate Implementation
//
// Purpose: Implements a Multilayer Perceptron (MLP) forward inference engine
//          for Task F (Neural Network Physics Surrogate).
// ============================================================================

#include "neural_surrogate.hpp"

#include <cmath>
#include <chrono>
#include <random>
#include <sstream>
#include <algorithm>

namespace workbench {
namespace neural {

// Converts activation function enum to string representation
std::string activation_to_string(ActivationFunction act) {
    switch (act) {
        case ActivationFunction::ReLU:      return "ReLU";
        case ActivationFunction::LeakyReLU: return "LeakyReLU";
        case ActivationFunction::Sigmoid:   return "Sigmoid";
        case ActivationFunction::Linear:    return "Linear";
        default:                            return "Unknown";
    }
}

// Parses string into activation function enum
ActivationFunction string_to_activation(const std::string& name) {
    std::string lower = name;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    if (lower == "relu")       return ActivationFunction::ReLU;
    if (lower == "leakyrelu" || lower == "leaky_relu") return ActivationFunction::LeakyReLU;
    if (lower == "sigmoid")    return ActivationFunction::Sigmoid;
    return ActivationFunction::Linear;
}

// Evaluates activation function for a single scalar value
double NeuralSurrogate::activate(double x, ActivationFunction act) {
    switch (act) {
        case ActivationFunction::ReLU:
            return x > 0.0 ? x : 0.0;

        case ActivationFunction::LeakyReLU:
            return x > 0.0 ? x : 0.01 * x;

        case ActivationFunction::Sigmoid:
            // Clamp exponent to prevent numerical underflow/overflow
            if (x < -60.0) return 0.0;
            if (x > 60.0)  return 1.0;
            return 1.0 / (1.0 + std::exp(-x));

        case ActivationFunction::Linear:
        default:
            return x;
    }
}

// Default constructor
NeuralSurrogate::NeuralSurrogate()
    : is_configured_(false), is_trained_(false) {}

// Constructor with architecture
NeuralSurrogate::NeuralSurrogate(const ModelArchitecture& arch)
    : is_configured_(false), is_trained_(false) {
    std::string err;
    configure(arch, err);
}

// Configures the model architecture and dimensions
bool NeuralSurrogate::configure(const ModelArchitecture& arch, std::string& error_msg) {
    if (arch.input_dim <= 0) {
        error_msg = "Input dimension must be greater than zero (received " + std::to_string(arch.input_dim) + ").";
        return false;
    }
    if (arch.output_dim <= 0) {
        error_msg = "Output dimension must be greater than zero (received " + std::to_string(arch.output_dim) + ").";
        return false;
    }
    for (size_t i = 0; i < arch.hidden_dims.size(); ++i) {
        if (arch.hidden_dims[i] <= 0) {
            error_msg = "Hidden layer " + std::to_string(i) + " dimension must be greater than zero (received " +
                        std::to_string(arch.hidden_dims[i]) + ").";
            return false;
        }
    }

    architecture_ = arch;
    layers_.clear();
    weights_.clear();

    // Construct layer definitions
    if (arch.hidden_dims.empty()) {
        // Direct single layer mapping input to output
        LayerConfig layer;
        layer.input_dim = arch.input_dim;
        layer.output_dim = arch.output_dim;
        layer.activation = arch.output_activation;
        layers_.push_back(layer);
    } else {
        // First hidden layer
        LayerConfig first;
        first.input_dim = arch.input_dim;
        first.output_dim = arch.hidden_dims[0];
        first.activation = arch.hidden_activation;
        layers_.push_back(first);

        // Intermediate hidden layers
        for (size_t i = 1; i < arch.hidden_dims.size(); ++i) {
            LayerConfig mid;
            mid.input_dim = arch.hidden_dims[i - 1];
            mid.output_dim = arch.hidden_dims[i];
            mid.activation = arch.hidden_activation;
            layers_.push_back(mid);
        }

        // Output layer
        LayerConfig out;
        out.input_dim = arch.hidden_dims.back();
        out.output_dim = arch.output_dim;
        out.activation = arch.output_activation;
        layers_.push_back(out);
    }

    // Allocate storage for weights and biases
    weights_.resize(layers_.size());
    for (size_t l = 0; l < layers_.size(); ++l) {
        weights_[l].weights.assign(layers_[l].output_dim, std::vector<double>(layers_[l].input_dim, 0.0));
        weights_[l].biases.assign(layers_[l].output_dim, 0.0);
    }

    scalers_ = DatasetScalers();
    is_configured_ = true;
    is_trained_ = false;
    return true;
}

const ModelArchitecture& NeuralSurrogate::get_architecture() const {
    return architecture_;
}

size_t NeuralSurrogate::get_num_layers() const {
    return layers_.size();
}

const std::vector<LayerConfig>& NeuralSurrogate::get_layer_configs() const {
    return layers_;
}

bool NeuralSurrogate::is_configured() const {
    return is_configured_;
}

// Sets weights and biases for a specific layer with strict dimension and finite checks
bool NeuralSurrogate::set_layer_weights(size_t layer_idx,
                                        const std::vector<std::vector<double>>& weights,
                                        const std::vector<double>& biases,
                                        std::string& error_msg) {
    if (!is_configured_) {
        error_msg = "Model architecture must be configured before setting weights.";
        return false;
    }
    if (layer_idx >= layers_.size()) {
        error_msg = "Layer index " + std::to_string(layer_idx) + " is out of bounds (total layers: " +
                    std::to_string(layers_.size()) + ").";
        return false;
    }

    const auto& layer = layers_[layer_idx];
    if (weights.size() != static_cast<size_t>(layer.output_dim)) {
        error_msg = "Weight row count mismatch: expected " + std::to_string(layer.output_dim) +
                    ", received " + std::to_string(weights.size()) + ".";
        return false;
    }

    for (size_t j = 0; j < weights.size(); ++j) {
        if (weights[j].size() != static_cast<size_t>(layer.input_dim)) {
            error_msg = "Weight row " + std::to_string(j) + " column count mismatch: expected " +
                        std::to_string(layer.input_dim) + ", received " + std::to_string(weights[j].size()) + ".";
            return false;
        }
        for (size_t i = 0; i < weights[j].size(); ++i) {
            double w = weights[j][i];
            if (std::isnan(w) || std::isinf(w)) {
                error_msg = "Invalid weight value (NaN or Infinity) at layer " + std::to_string(layer_idx) +
                            ", neuron " + std::to_string(j) + ", input " + std::to_string(i) + ".";
                return false;
            }
        }
    }

    if (biases.size() != static_cast<size_t>(layer.output_dim)) {
        error_msg = "Bias vector dimension mismatch: expected " + std::to_string(layer.output_dim) +
                    ", received " + std::to_string(biases.size()) + ".";
        return false;
    }

    for (size_t j = 0; j < biases.size(); ++j) {
        double b = biases[j];
        if (std::isnan(b) || std::isinf(b)) {
            error_msg = "Invalid bias value (NaN or Infinity) at layer " + std::to_string(layer_idx) +
                        ", neuron " + std::to_string(j) + ".";
            return false;
        }
    }

    weights_[layer_idx].weights = weights;
    weights_[layer_idx].biases = biases;
    return true;
}

const LayerWeights& NeuralSurrogate::get_layer_weights(size_t layer_idx) const {
    return weights_.at(layer_idx);
}

// Deterministic pseudo-random initialization for architecture demonstration (He / Kaiming init)
bool NeuralSurrogate::initialize_demo_weights(uint32_t seed) {
    if (!is_configured_) {
        return false;
    }

    std::mt19937 rng(seed);

    for (size_t l = 0; l < layers_.size(); ++l) {
        int in_dim = layers_[l].input_dim;
        int out_dim = layers_[l].output_dim;

        // He (Kaiming) normal distribution: stddev = sqrt(2.0 / fan_in)
        double stddev = std::sqrt(2.0 / static_cast<double>(in_dim));
        std::normal_distribution<double> dist(0.0, stddev);

        weights_[l].weights.assign(out_dim, std::vector<double>(in_dim, 0.0));
        weights_[l].biases.assign(out_dim, 0.0);

        for (int j = 0; j < out_dim; ++j) {
            for (int i = 0; i < in_dim; ++i) {
                weights_[l].weights[j][i] = dist(rng);
            }
            // Small baseline bias
            weights_[l].biases[j] = 0.0;
        }
    }

    is_trained_ = false; // Mark explicitly as untrained demo weights
    return true;
}

// Executes a raw normalized forward propagation pass
PredictionResult NeuralSurrogate::predict(const std::vector<double>& inputs) const {
    PredictionResult result;

    if (!is_configured_) {
        result.error_message = "Neural surrogate model architecture has not been configured.";
        return result;
    }

    if (inputs.empty()) {
        result.error_message = "Input vector is empty.";
        return result;
    }

    if (inputs.size() != static_cast<size_t>(architecture_.input_dim)) {
        result.error_message = "Input dimension mismatch: model expects " +
                               std::to_string(architecture_.input_dim) + " features, but received " +
                               std::to_string(inputs.size()) + ".";
        return result;
    }

    // Check for NaN or Inf values in input vector
    for (size_t i = 0; i < inputs.size(); ++i) {
        double val = inputs[i];
        if (std::isnan(val) || std::isinf(val)) {
            result.error_message = "Invalid input feature at index " + std::to_string(i) +
                                   ": NaN or Infinity value rejected.";
            return result;
        }
    }

    // Forward propagation through layers with high-resolution timing
    auto t_start = std::chrono::steady_clock::now();

    std::vector<double> current = inputs;

    for (size_t l = 0; l < layers_.size(); ++l) {
        const auto& layer = layers_[l];
        const auto& lw = weights_[l];

        std::vector<double> next(layer.output_dim, 0.0);

        for (int j = 0; j < layer.output_dim; ++j) {
            double sum = lw.biases[j];
            for (int i = 0; i < layer.input_dim; ++i) {
                sum += lw.weights[j][i] * current[i];
            }
            next[j] = activate(sum, layer.activation);
        }

        current = std::move(next);
    }

    auto t_end = std::chrono::steady_clock::now();
    result.inference_time_us = std::chrono::duration<double, std::micro>(t_end - t_start).count();
    result.output = std::move(current);
    result.success = true;

    return result;
}

void NeuralSurrogate::set_scalers(const DatasetScalers& scalers) {
    scalers_ = scalers;
}

const DatasetScalers& NeuralSurrogate::get_scalers() const {
    return scalers_;
}

bool NeuralSurrogate::has_scalers() const {
    return scalers_.is_valid &&
           scalers_.input_scalers.size() == static_cast<size_t>(architecture_.input_dim) &&
           scalers_.output_scalers.size() == static_cast<size_t>(architecture_.output_dim);
}

// Executes prediction directly on unnormalized physical inputs [k, q, T_left, T_right]
// and returns predicted nodal temperatures in degrees Celsius (°C)
PredictionResult NeuralSurrogate::predict_physical(const std::vector<double>& physical_inputs) const {
    PredictionResult result;

    if (!is_configured_) {
        result.error_message = "Neural surrogate model architecture has not been configured.";
        return result;
    }
    if (!has_scalers()) {
        result.error_message = "Feature scaling parameters are not configured on surrogate model.";
        return result;
    }
    if (physical_inputs.size() != static_cast<size_t>(architecture_.input_dim)) {
        result.error_message = "Physical input dimension mismatch: expected " +
                               std::to_string(architecture_.input_dim) + ", got " +
                               std::to_string(physical_inputs.size()) + ".";
        return result;
    }

    // Check for NaN or Inf in physical inputs
    for (size_t i = 0; i < physical_inputs.size(); ++i) {
        if (std::isnan(physical_inputs[i]) || std::isinf(physical_inputs[i])) {
            result.error_message = "Invalid physical input at index " + std::to_string(i) + ": NaN or Inf rejected.";
            return result;
        }
    }

    // Normalize input features into [0, 1] range
    std::vector<double> norm_inputs(physical_inputs.size());
    for (size_t i = 0; i < physical_inputs.size(); ++i) {
        norm_inputs[i] = scalers_.input_scalers[i].normalize(physical_inputs[i]);
    }

    // Forward inference
    auto raw_res = predict(norm_inputs);
    if (!raw_res.success) {
        return raw_res;
    }

    // Denormalize output nodal temperatures into physical °C
    std::vector<double> physical_output(raw_res.output.size());
    for (size_t j = 0; j < raw_res.output.size(); ++j) {
        physical_output[j] = scalers_.output_scalers[j].denormalize(raw_res.output[j]);
    }

    result.success = true;
    result.output = std::move(physical_output);
    result.inference_time_us = raw_res.inference_time_us;
    return result;
}

bool NeuralSurrogate::is_trained() const {
    return is_trained_;
}

void NeuralSurrogate::set_trained(bool trained) {
    is_trained_ = trained;
}

std::string NeuralSurrogate::get_status_description() const {
    if (!is_trained_) {
        return "Untrained Architecture Demonstration Engine. Forward propagation and inference "
               "logic are verified, but network weights have not been trained or calibrated "
               "against FEM simulation data.";
    }
    return "Trained Neural Surrogate Model calibrated against FEM thermal solutions.";
}

// Default architecture for 1D Thermal FEM problem
ModelArchitecture NeuralSurrogate::create_default_thermal_architecture() {
    ModelArchitecture arch;
    arch.input_dim = 4;                           // [conductivity k, heat_gen q, T_left, T_right]
    arch.hidden_dims = {32, 32};                  // Two 32-neuron hidden layers
    arch.output_dim = 41;                         // 41 nodal temperatures
    arch.hidden_activation = ActivationFunction::ReLU;
    arch.output_activation = ActivationFunction::Linear;
    return arch;
}

} // namespace neural
} // namespace workbench
