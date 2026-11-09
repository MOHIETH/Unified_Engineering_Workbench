// ============================================================================
// Unified Engineering Workbench - Neural Physics Training Pipeline Implementation
//
// Purpose: Implements data generation from 1D Thermal FEM, safe feature
//          normalization, Backpropagation with Adam optimization, model evaluation,
//          and performance benchmarking.
// ============================================================================

#include "neural_training.hpp"

#include <cmath>
#include <chrono>
#include <random>
#include <algorithm>
#include <numeric>
#include <iostream>
#include <sstream>
#include <iomanip>

namespace workbench {
namespace neural {

// Generates a dataset of physical problems solved with the real Thermal FEM solver
ThermalDataset generate_fem_dataset(int train_count,
                                    int val_count,
                                    uint32_t seed,
                                    const ThermalParameterRange& range) {
    ThermalDataset dataset;
    auto t_start = std::chrono::steady_clock::now();

    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dist_k(range.k_min, range.k_max);
    std::uniform_real_distribution<double> dist_q(range.q_min, range.q_max);
    std::uniform_real_distribution<double> dist_tl(range.t_left_min, range.t_left_max);
    std::uniform_real_distribution<double> dist_tr(range.t_right_min, range.t_right_max);

    int total_samples = train_count + val_count;
    dataset.train_samples.reserve(train_count);
    dataset.val_samples.reserve(val_count);

    for (int s = 0; s < total_samples; ++s) {
        ThermalSample sample;
        sample.params.length = range.length;
        sample.params.area = range.area;
        sample.params.conductivity = dist_k(rng);
        sample.params.heat_generation = dist_q(rng);
        sample.params.t_left = dist_tl(rng);
        sample.params.t_right = dist_tr(rng);
        sample.params.elements = range.elements;

        // Physical inputs vector: [k, q, T_left, T_right]
        sample.inputs = {
            sample.params.conductivity,
            sample.params.heat_generation,
            sample.params.t_left,
            sample.params.t_right
        };

        // Solve using real Thermal FEM solver
        auto mesh_sol = thermal_fem::solve_1d_fem(sample.params, range.elements);
        sample.targets.resize(mesh_sol.nodes.size());
        for (size_t i = 0; i < mesh_sol.nodes.size(); ++i) {
            sample.targets[i] = mesh_sol.nodes[i].t_fem;
        }

        if (s < train_count) {
            dataset.train_samples.push_back(std::move(sample));
        } else {
            dataset.val_samples.push_back(std::move(sample));
        }
    }

    // Compute feature scalers exclusively on the training partition to prevent leakage
    dataset.scalers = compute_dataset_scalers(dataset.train_samples);

    auto t_end = std::chrono::steady_clock::now();
    dataset.generation_time_ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();

    return dataset;
}

// Computes min-max scalers from training samples with zero-range protection
DatasetScalers compute_dataset_scalers(const std::vector<ThermalSample>& train_samples) {
    DatasetScalers scalers;
    if (train_samples.empty()) {
        scalers.is_valid = false;
        return scalers;
    }

    size_t in_dim = train_samples[0].inputs.size();
    size_t out_dim = train_samples[0].targets.size();

    scalers.input_scalers.resize(in_dim);
    scalers.output_scalers.resize(out_dim);

    // Initialize bounds
    for (size_t i = 0; i < in_dim; ++i) {
        scalers.input_scalers[i].min_val = train_samples[0].inputs[i];
        scalers.input_scalers[i].max_val = train_samples[0].inputs[i];
    }
    for (size_t j = 0; j < out_dim; ++j) {
        scalers.output_scalers[j].min_val = train_samples[0].targets[j];
        scalers.output_scalers[j].max_val = train_samples[0].targets[j];
    }

    // Accumulate min and max
    for (const auto& sample : train_samples) {
        for (size_t i = 0; i < in_dim; ++i) {
            scalers.input_scalers[i].min_val = std::min(scalers.input_scalers[i].min_val, sample.inputs[i]);
            scalers.input_scalers[i].max_val = std::max(scalers.input_scalers[i].max_val, sample.inputs[i]);
        }
        for (size_t j = 0; j < out_dim; ++j) {
            scalers.output_scalers[j].min_val = std::min(scalers.output_scalers[j].min_val, sample.targets[j]);
            scalers.output_scalers[j].max_val = std::max(scalers.output_scalers[j].max_val, sample.targets[j]);
        }
    }

    // Safeguard against identical min/max (division by zero prevention)
    for (size_t i = 0; i < in_dim; ++i) {
        if (std::abs(scalers.input_scalers[i].max_val - scalers.input_scalers[i].min_val) < 1.0e-9) {
            scalers.input_scalers[i].min_val -= 1.0;
            scalers.input_scalers[i].max_val += 1.0;
        }
    }
    for (size_t j = 0; j < out_dim; ++j) {
        if (std::abs(scalers.output_scalers[j].max_val - scalers.output_scalers[j].min_val) < 1.0e-9) {
            scalers.output_scalers[j].min_val -= 1.0;
            scalers.output_scalers[j].max_val += 1.0;
        }
    }

    scalers.is_valid = true;
    return scalers;
}

// Trains the NeuralSurrogate model using Backpropagation and Adam optimization
TrainingHistory train_surrogate_model(NeuralSurrogate& model,
                                     const ThermalDataset& dataset,
                                     const TrainingConfig& config) {
    TrainingHistory history;
    auto t_start = std::chrono::steady_clock::now();

    if (dataset.train_samples.empty() || !dataset.scalers.is_valid) {
        return history;
    }

    // Configure model if unconfigured
    if (!model.is_configured()) {
        std::string err;
        model.configure(NeuralSurrogate::create_default_thermal_architecture(), err);
    }

    // Initialize deterministic starting weights
    model.initialize_demo_weights(config.seed);

    size_t num_layers = model.get_num_layers();
    std::vector<LayerWeights> working_weights(num_layers);
    for (size_t l = 0; l < num_layers; ++l) {
        working_weights[l] = model.get_layer_weights(l);
    }

    const auto& layer_configs = model.get_layer_configs();

    // Adam optimizer moment accumulators
    std::vector<std::vector<std::vector<double>>> mW(num_layers);
    std::vector<std::vector<std::vector<double>>> vW(num_layers);
    std::vector<std::vector<double>> mb(num_layers);
    std::vector<std::vector<double>> vb(num_layers);

    for (size_t l = 0; l < num_layers; ++l) {
        int out_d = layer_configs[l].output_dim;
        int in_d = layer_configs[l].input_dim;
        mW[l].assign(out_d, std::vector<double>(in_d, 0.0));
        vW[l].assign(out_d, std::vector<double>(in_d, 0.0));
        mb[l].assign(out_d, 0.0);
        vb[l].assign(out_d, 0.0);
    }

    // Pre-normalize training data into normalized matrices
    size_t num_samples = dataset.train_samples.size();
    size_t in_features = dataset.train_samples[0].inputs.size();
    size_t out_features = dataset.train_samples[0].targets.size();

    std::vector<std::vector<double>> norm_X(num_samples, std::vector<double>(in_features));
    std::vector<std::vector<double>> norm_Y(num_samples, std::vector<double>(out_features));

    for (size_t s = 0; s < num_samples; ++s) {
        for (size_t i = 0; i < in_features; ++i) {
            norm_X[s][i] = dataset.scalers.input_scalers[i].normalize(dataset.train_samples[s].inputs[i]);
        }
        for (size_t j = 0; j < out_features; ++j) {
            norm_Y[s][j] = dataset.scalers.output_scalers[j].normalize(dataset.train_samples[s].targets[j]);
        }
    }

    history.epoch_losses.reserve(config.epochs);
    int adam_step = 0;

    // Mini-batch gradient buffers
    std::vector<std::vector<std::vector<double>>> grad_W(num_layers);
    std::vector<std::vector<double>> grad_b(num_layers);
    for (size_t l = 0; l < num_layers; ++l) {
        grad_W[l].assign(layer_configs[l].output_dim, std::vector<double>(layer_configs[l].input_dim, 0.0));
        grad_b[l].assign(layer_configs[l].output_dim, 0.0);
    }

    // Training loop
    for (int epoch = 0; epoch < config.epochs; ++epoch) {
        double epoch_mse_sum = 0.0;

        for (size_t b_start = 0; b_start < num_samples; b_start += config.batch_size) {
            size_t b_end = std::min(b_start + config.batch_size, num_samples);
            size_t batch_count = b_end - b_start;

            // Clear batch gradients
            for (size_t l = 0; l < num_layers; ++l) {
                for (size_t j = 0; j < grad_W[l].size(); ++j) {
                    std::fill(grad_W[l][j].begin(), grad_W[l][j].end(), 0.0);
                }
                std::fill(grad_b[l].begin(), grad_b[l].end(), 0.0);
            }

            // Accumulate gradients across batch
            for (size_t s = b_start; s < b_end; ++s) {
                // Forward pass with activation caching
                std::vector<std::vector<double>> a(num_layers + 1);
                std::vector<std::vector<double>> z(num_layers);

                a[0] = norm_X[s];

                for (size_t l = 0; l < num_layers; ++l) {
                    const auto& lc = layer_configs[l];
                    const auto& lw = working_weights[l];
                    z[l].resize(lc.output_dim, 0.0);
                    a[l + 1].resize(lc.output_dim, 0.0);

                    for (int j = 0; j < lc.output_dim; ++j) {
                        double sum = lw.biases[j];
                        for (int i = 0; i < lc.input_dim; ++i) {
                            sum += lw.weights[j][i] * a[l][i];
                        }
                        z[l][j] = sum;
                        a[l + 1][j] = NeuralSurrogate::activate(sum, lc.activation);
                    }
                }

                // Sample MSE loss
                const auto& y_pred = a[num_layers];
                const auto& y_true = norm_Y[s];
                double sample_loss = 0.0;
                for (size_t k = 0; k < out_features; ++k) {
                    double diff = y_pred[k] - y_true[k];
                    sample_loss += diff * diff;
                }
                epoch_mse_sum += sample_loss / static_cast<double>(out_features);

                // Backward pass: output layer error delta
                std::vector<std::vector<double>> delta(num_layers);
                size_t out_idx = num_layers - 1;
                delta[out_idx].resize(out_features);
                for (size_t k = 0; k < out_features; ++k) {
                    // Linear output derivative is 1.0
                    delta[out_idx][k] = (2.0 / static_cast<double>(out_features)) * (y_pred[k] - y_true[k]);
                }

                // Backpropagate through hidden layers
                for (int l = static_cast<int>(num_layers) - 2; l >= 0; --l) {
                    const auto& curr_lc = layer_configs[l];
                    const auto& next_lc = layer_configs[l + 1];
                    const auto& next_weights = working_weights[l + 1].weights;
                    delta[l].resize(curr_lc.output_dim, 0.0);

                    for (int j = 0; j < curr_lc.output_dim; ++j) {
                        double sum = 0.0;
                        for (int k = 0; k < next_lc.output_dim; ++k) {
                            sum += next_weights[k][j] * delta[l + 1][k];
                        }
                        // Derivative of activation function
                        double d_act = 1.0;
                        if (curr_lc.activation == ActivationFunction::LeakyReLU) {
                            d_act = z[l][j] > 0.0 ? 1.0 : 0.01;
                        } else if (curr_lc.activation == ActivationFunction::ReLU) {
                            d_act = z[l][j] > 0.0 ? 1.0 : 0.0;
                        } else if (curr_lc.activation == ActivationFunction::Sigmoid) {
                            double sig = a[l + 1][j];
                            d_act = sig * (1.0 - sig);
                        }
                        delta[l][j] = sum * d_act;
                    }
                }

                // Accumulate sample gradients into batch gradients
                for (size_t l = 0; l < num_layers; ++l) {
                    const auto& lc = layer_configs[l];
                    for (int j = 0; j < lc.output_dim; ++j) {
                        grad_b[l][j] += delta[l][j];
                        for (int i = 0; i < lc.input_dim; ++i) {
                            grad_W[l][j][i] += delta[l][j] * a[l][i];
                        }
                    }
                }
            }

            // Adam optimizer parameter updates
            ++adam_step;
            double inv_batch = 1.0 / static_cast<double>(batch_count);
            double bc1 = 1.0 - std::pow(config.beta1, adam_step);
            double bc2 = 1.0 - std::pow(config.beta2, adam_step);

            for (size_t l = 0; l < num_layers; ++l) {
                const auto& lc = layer_configs[l];
                for (int j = 0; j < lc.output_dim; ++j) {
                    // Bias update
                    double gb = grad_b[l][j] * inv_batch;
                    mb[l][j] = config.beta1 * mb[l][j] + (1.0 - config.beta1) * gb;
                    vb[l][j] = config.beta2 * vb[l][j] + (1.0 - config.beta2) * gb * gb;
                    double mb_hat = mb[l][j] / bc1;
                    double vb_hat = vb[l][j] / bc2;
                    working_weights[l].biases[j] -= config.learning_rate * mb_hat / (std::sqrt(vb_hat) + config.epsilon);

                    // Weight update
                    for (int i = 0; i < lc.input_dim; ++i) {
                        double gw = grad_W[l][j][i] * inv_batch;
                        mW[l][j][i] = config.beta1 * mW[l][j][i] + (1.0 - config.beta1) * gw;
                        vW[l][j][i] = config.beta2 * vW[l][j][i] + (1.0 - config.beta2) * gw * gw;
                        double mw_hat = mW[l][j][i] / bc1;
                        double vw_hat = vW[l][j][i] / bc2;
                        working_weights[l].weights[j][i] -= config.learning_rate * mw_hat / (std::sqrt(vw_hat) + config.epsilon);
                    }
                }
            }
        }

        double mean_epoch_loss = epoch_mse_sum / static_cast<double>(num_samples);
        history.epoch_losses.push_back(mean_epoch_loss);
    }

    // Apply trained weights, biases, and scalers to the surrogate model
    std::string err;
    for (size_t l = 0; l < num_layers; ++l) {
        model.set_layer_weights(l, working_weights[l].weights, working_weights[l].biases, err);
    }
    model.set_scalers(dataset.scalers);
    model.set_trained(true);

    auto t_end = std::chrono::steady_clock::now();
    history.training_time_ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();
    history.initial_loss = history.epoch_losses.empty() ? 0.0 : history.epoch_losses.front();
    history.final_loss = history.epoch_losses.empty() ? 0.0 : history.epoch_losses.back();
    history.converged = (history.final_loss < history.initial_loss * 0.1);

    return history;
}

// Evaluates surrogate model predictions against true FEM targets
EvaluationMetrics evaluate_model(const NeuralSurrogate& model,
                                const std::vector<ThermalSample>& test_samples) {
    EvaluationMetrics metrics;
    if (test_samples.empty()) {
        return metrics;
    }

    auto t_start = std::chrono::steady_clock::now();
    size_t total_samples = test_samples.size();
    size_t num_nodes = test_samples[0].targets.size();
    double total_points = static_cast<double>(total_samples * num_nodes);

    double sum_abs_error = 0.0;
    double sum_sq_error = 0.0;
    double max_err = 0.0;
    double sum_rel_error_pct = 0.0;
    double valid_rel_count = 0.0;

    // For R^2 calculation
    double target_sum = 0.0;
    for (const auto& sample : test_samples) {
        for (double t : sample.targets) {
            target_sum += t;
        }
    }
    double target_mean = target_sum / total_points;
    double ss_tot = 0.0;
    double ss_res = 0.0;

    for (const auto& sample : test_samples) {
        auto pred = model.predict_physical(sample.inputs);
        if (!pred.success) {
            continue;
        }

        for (size_t j = 0; j < num_nodes; ++j) {
            double actual = sample.targets[j];
            double predicted = pred.output[j];
            double err = std::abs(predicted - actual);

            sum_abs_error += err;
            sum_sq_error += err * err;
            max_err = std::max(max_err, err);

            // Relative error (guard against division by near-zero temperatures)
            if (std::abs(actual) > 1.0e-3) {
                sum_rel_error_pct += (err / std::abs(actual)) * 100.0;
                valid_rel_count += 1.0;
            }

            ss_res += (predicted - actual) * (predicted - actual);
            ss_tot += (actual - target_mean) * (actual - target_mean);
        }
    }

    auto t_end = std::chrono::steady_clock::now();
    metrics.total_eval_time_us = std::chrono::duration<double, std::micro>(t_end - t_start).count();
    metrics.avg_latency_us = metrics.total_eval_time_us / static_cast<double>(total_samples);
    metrics.evaluated_samples = static_cast<int>(total_samples);

    metrics.mae_c = sum_abs_error / total_points;
    metrics.rmse_c = std::sqrt(sum_sq_error / total_points);
    metrics.max_error_c = max_err;
    metrics.mean_relative_error_pct = valid_rel_count > 0.0 ? (sum_rel_error_pct / valid_rel_count) : 0.0;
    metrics.r_squared = ss_tot > 1.0e-12 ? (1.0 - (ss_res / ss_tot)) : 1.0;

    return metrics;
}

// Measures and compares runtime latencies of FEM solver and Neural Surrogate
LatencyComparison compare_latencies(const NeuralSurrogate& model,
                                    const std::vector<ThermalSample>& test_samples,
                                    int repetitions) {
    LatencyComparison comp;
    if (test_samples.empty() || repetitions <= 0) {
        return comp;
    }

    comp.test_cases = static_cast<int>(test_samples.size());
    comp.repetitions_per_case = repetitions;

    // Benchmark FEM solver
    auto t_fem_start = std::chrono::steady_clock::now();
    for (int rep = 0; rep < repetitions; ++rep) {
        for (const auto& sample : test_samples) {
            auto res = thermal_fem::solve_1d_fem(sample.params, sample.params.elements);
            (void)res; // Prevent compiler optimization
        }
    }
    auto t_fem_end = std::chrono::steady_clock::now();

    // Benchmark Neural Surrogate predict_physical
    auto t_nn_start = std::chrono::steady_clock::now();
    for (int rep = 0; rep < repetitions; ++rep) {
        for (const auto& sample : test_samples) {
            auto res = model.predict_physical(sample.inputs);
            (void)res; // Prevent compiler optimization
        }
    }
    auto t_nn_end = std::chrono::steady_clock::now();

    double total_evals = static_cast<double>(test_samples.size() * repetitions);
    double fem_total_us = std::chrono::duration<double, std::micro>(t_fem_end - t_fem_start).count();
    double nn_total_us = std::chrono::duration<double, std::micro>(t_nn_end - t_nn_start).count();

    comp.fem_avg_latency_us = fem_total_us / total_evals;
    comp.neural_avg_latency_us = nn_total_us / total_evals;
    comp.speedup_ratio = comp.neural_avg_latency_us > 1.0e-6 ?
                         (comp.fem_avg_latency_us / comp.neural_avg_latency_us) : 1.0;

    return comp;
}

// ============================================================================
// Model Lifecycle Management Implementation
// ============================================================================

NeuralModelManager& NeuralModelManager::instance() {
    static NeuralModelManager s_mgr;
    return s_mgr;
}

NeuralModelManager::NeuralModelManager()
    : model_(NeuralSurrogate::create_default_thermal_architecture()),
      is_training_(false),
      has_metrics_(false),
      last_train_count_(0),
      last_val_count_(0) {}

void NeuralModelManager::reset() {
    std::lock_guard<std::mutex> lock(mutex_);
    model_ = NeuralSurrogate(NeuralSurrogate::create_default_thermal_architecture());
    is_training_ = false;
    has_metrics_ = false;
    last_train_count_ = 0;
    last_val_count_ = 0;
    last_metrics_ = EvaluationMetrics();
    last_history_ = TrainingHistory();
}

bool NeuralModelManager::is_trained() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return model_.is_trained();
}

bool NeuralModelManager::is_training() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return is_training_;
}

std::string NeuralModelManager::get_status_description() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return model_.get_status_description();
}

const NeuralSurrogate& NeuralModelManager::get_model() const {
    return model_;
}

const EvaluationMetrics& NeuralModelManager::get_last_metrics() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return last_metrics_;
}

const TrainingHistory& NeuralModelManager::get_last_history() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return last_history_;
}

int NeuralModelManager::get_train_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return last_train_count_;
}

int NeuralModelManager::get_val_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return last_val_count_;
}

bool NeuralModelManager::has_metrics() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return has_metrics_;
}

bool NeuralModelManager::train(const TrainingConfig& config,
                               int train_count,
                               int val_count,
                               TrainingHistory& out_history,
                               EvaluationMetrics& out_metrics,
                               std::string& out_error) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (is_training_) {
            out_error = "Training is already in progress on the server.";
            return false;
        }
        is_training_ = true;
    }

    try {
        ThermalParameterRange range;
        auto dataset = generate_fem_dataset(train_count, val_count, config.seed, range);

        NeuralSurrogate new_model(NeuralSurrogate::create_default_thermal_architecture());
        auto history = train_surrogate_model(new_model, dataset, config);
        auto metrics = evaluate_model(new_model, dataset.val_samples);

        {
            std::lock_guard<std::mutex> lock(mutex_);
            model_ = std::move(new_model);
            last_history_ = history;
            last_metrics_ = metrics;
            last_train_count_ = train_count;
            last_val_count_ = val_count;
            has_metrics_ = true;
            is_training_ = false;
        }

        out_history = history;
        out_metrics = metrics;
        return true;
    } catch (const std::exception& ex) {
        std::lock_guard<std::mutex> lock(mutex_);
        is_training_ = false;
        out_error = std::string("Training failed: ") + ex.what();
        return false;
    } catch (...) {
        std::lock_guard<std::mutex> lock(mutex_);
        is_training_ = false;
        out_error = "Training failed due to an unknown internal exception.";
        return false;
    }
}

PredictionResult NeuralModelManager::predict_physical(const std::vector<double>& inputs,
                                                      double& out_neural_latency_us,
                                                      std::string& out_error) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!model_.is_trained() || !model_.has_scalers()) {
        out_error = "Neural surrogate model has not been trained yet. Please call POST /api/neural/train first.";
        PredictionResult res;
        res.success = false;
        res.error_message = out_error;
        return res;
    }

    auto res = model_.predict_physical(inputs);
    if (!res.success) {
        out_error = res.error_message;
        return res;
    }
    out_neural_latency_us = res.inference_time_us;
    return res;
}

// ============================================================================
// REST API Parsing and Serialization Helpers
// ============================================================================

namespace {

std::string trim_str(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}

bool parse_double_val(const std::string& str, double& out) {
    if (str.empty()) return false;
    char* endptr = nullptr;
    out = std::strtod(str.c_str(), &endptr);
    if (endptr == str.c_str() || *endptr != '\0') return false;
    return !std::isnan(out) && !std::isinf(out);
}

bool parse_int_val(const std::string& str, int& out) {
    if (str.empty()) return false;
    char* endptr = nullptr;
    long v = std::strtol(str.c_str(), &endptr, 10);
    if (endptr == str.c_str() || *endptr != '\0') return false;
    out = static_cast<int>(v);
    return true;
}

// Helper to extract key-value tokens from simple flat JSON
std::vector<std::pair<std::string, std::string>> extract_json_pairs(const std::string& json_str) {
    std::vector<std::pair<std::string, std::string>> pairs;
    size_t i = 0;
    size_t n = json_str.size();

    while (i < n) {
        if (json_str[i] == '"') {
            size_t key_start = ++i;
            while (i < n && json_str[i] != '"') ++i;
            if (i >= n) break;
            std::string key = json_str.substr(key_start, i - key_start);
            ++i;

            while (i < n && (json_str[i] == ' ' || json_str[i] == ':' || json_str[i] == '\t' || json_str[i] == '\r' || json_str[i] == '\n')) {
                ++i;
            }
            if (i >= n) break;

            std::string val;
            if (json_str[i] == '"') {
                size_t val_start = ++i;
                while (i < n && json_str[i] != '"') ++i;
                val = json_str.substr(val_start, i - val_start);
                if (i < n) ++i;
            } else {
                size_t val_start = i;
                while (i < n && json_str[i] != ',' && json_str[i] != '}' && json_str[i] != '\n' && json_str[i] != '\r') {
                    ++i;
                }
                val = trim_str(json_str.substr(val_start, i - val_start));
            }
            pairs.emplace_back(key, val);
        } else {
            ++i;
        }
    }
    return pairs;
}

} // anonymous namespace

bool parse_neural_train_json(const std::string& json_str,
                             TrainingConfig& out_config,
                             int& out_train_count,
                             int& out_val_count,
                             std::string& out_error) {
    out_config.epochs = 250;
    out_config.batch_size = 16;
    out_config.learning_rate = 0.005;
    out_config.seed = 42;
    out_train_count = 160;
    out_val_count = 40;

    std::string trimmed = trim_str(json_str);
    if (trimmed.empty() || trimmed == "{}") {
        return true;
    }

    auto pairs = extract_json_pairs(trimmed);
    for (const auto& pair : pairs) {
        const std::string& key = pair.first;
        const std::string& val = pair.second;
        int iv = 0;
        double dv = 0.0;

        if (key == "epochs") {
            if (!parse_int_val(val, iv) || iv < 1 || iv > 2000) {
                out_error = "Invalid value for 'epochs': expected integer between 1 and 2000, got '" + val + "'.";
                return false;
            }
            out_config.epochs = iv;
        } else if (key == "batch_size") {
            if (!parse_int_val(val, iv) || iv < 1 || iv > 256) {
                out_error = "Invalid value for 'batch_size': expected integer between 1 and 256, got '" + val + "'.";
                return false;
            }
            out_config.batch_size = iv;
        } else if (key == "learning_rate") {
            if (!parse_double_val(val, dv) || dv <= 0.0 || dv > 1.0) {
                out_error = "Invalid value for 'learning_rate': expected real number between 1e-5 and 1.0, got '" + val + "'.";
                return false;
            }
            out_config.learning_rate = dv;
        } else if (key == "train_count") {
            if (!parse_int_val(val, iv) || iv < 10 || iv > 1000) {
                out_error = "Invalid value for 'train_count': expected integer between 10 and 1000, got '" + val + "'.";
                return false;
            }
            out_train_count = iv;
        } else if (key == "val_count") {
            if (!parse_int_val(val, iv) || iv < 5 || iv > 500) {
                out_error = "Invalid value for 'val_count': expected integer between 5 and 500, got '" + val + "'.";
                return false;
            }
            out_val_count = iv;
        } else if (key == "seed") {
            if (!parse_int_val(val, iv) || iv < 0) {
                out_error = "Invalid value for 'seed': expected non-negative integer, got '" + val + "'.";
                return false;
            }
            out_config.seed = static_cast<uint32_t>(iv);
        }
    }
    return true;
}

bool parse_neural_predict_json(const std::string& json_str,
                               thermal_fem::ThermalParameters& out_params,
                               std::string& out_error) {
    std::string trimmed = trim_str(json_str);
    if (trimmed.empty() || trimmed == "{}") {
        out_error = "Empty request body. Please provide physical parameters for prediction.";
        return false;
    }

    out_params.length = 1.0;
    out_params.area = 1.0e-4;
    out_params.elements = 40;

    bool has_k = false;
    bool has_q = false;
    bool has_tl = false;
    bool has_tr = false;

    auto pairs = extract_json_pairs(trimmed);
    for (const auto& pair : pairs) {
        const std::string& key = pair.first;
        const std::string& val = pair.second;
        double dv = 0.0;

        if (key == "conductivity") {
            if (!parse_double_val(val, dv)) {
                out_error = "Invalid value for 'conductivity': expected finite real number, got '" + val + "'.";
                return false;
            }
            out_params.conductivity = dv;
            has_k = true;
        } else if (key == "heat_generation") {
            if (!parse_double_val(val, dv)) {
                out_error = "Invalid value for 'heat_generation': expected finite real number, got '" + val + "'.";
                return false;
            }
            out_params.heat_generation = dv;
            has_q = true;
        } else if (key == "t_left") {
            if (!parse_double_val(val, dv)) {
                out_error = "Invalid value for 't_left': expected finite real number, got '" + val + "'.";
                return false;
            }
            out_params.t_left = dv;
            has_tl = true;
        } else if (key == "t_right") {
            if (!parse_double_val(val, dv)) {
                out_error = "Invalid value for 't_right': expected finite real number, got '" + val + "'.";
                return false;
            }
            out_params.t_right = dv;
            has_tr = true;
        }
    }

    if (!has_k) { out_error = "Missing required parameter 'conductivity'."; return false; }
    if (!has_q) { out_error = "Missing required parameter 'heat_generation'."; return false; }
    if (!has_tl) { out_error = "Missing required parameter 't_left'."; return false; }
    if (!has_tr) { out_error = "Missing required parameter 't_right'."; return false; }

    // Physical parameter validity checks
    if (out_params.conductivity <= 0.0) {
        out_error = "Invalid parameter: conductivity must be a positive number.";
        return false;
    }
    if (out_params.heat_generation < 0.0) {
        out_error = "Invalid parameter: heat_generation must be non-negative.";
        return false;
    }
    return true;
}

std::string neural_train_response_to_json(const TrainingHistory& history,
                                          const EvaluationMetrics& metrics,
                                          int train_count,
                                          int val_count) {
    std::ostringstream json;
    json << std::fixed << std::setprecision(6);
    json << "{\n";
    json << "  \"status\": \"ok\",\n";
    json << "  \"service\": \"Neural Network Physics Surrogate Training\",\n";
    json << "  \"model_ready\": true,\n";
    json << "  \"training\": {\n";
    json << "    \"epochs\": " << history.epoch_losses.size() << ",\n";
    json << "    \"train_samples\": " << train_count << ",\n";
    json << "    \"val_samples\": " << val_count << ",\n";
    json << "    \"training_time_ms\": " << history.training_time_ms << ",\n";
    json << "    \"initial_loss\": " << history.initial_loss << ",\n";
    json << "    \"final_loss\": " << history.final_loss << ",\n";
    double loss_red = history.initial_loss > 1.0e-12 ?
                      ((1.0 - history.final_loss / history.initial_loss) * 100.0) : 0.0;
    json << "    \"loss_reduction_pct\": " << loss_red << ",\n";
    json << "    \"converged\": " << (history.converged ? "true" : "false") << "\n";
    json << "  },\n";
    json << "  \"validation_metrics\": {\n";
    json << "    \"mae_c\": " << metrics.mae_c << ",\n";
    json << "    \"rmse_c\": " << metrics.rmse_c << ",\n";
    json << "    \"max_error_c\": " << metrics.max_error_c << ",\n";
    json << "    \"mean_relative_error_pct\": " << metrics.mean_relative_error_pct << ",\n";
    json << "    \"r_squared\": " << metrics.r_squared << ",\n";
    json << "    \"evaluated_samples\": " << metrics.evaluated_samples << ",\n";
    json << "    \"avg_latency_us\": " << metrics.avg_latency_us << "\n";
    json << "  }\n";
    json << "}\n";
    return json.str();
}

std::string neural_predict_response_to_json(const thermal_fem::ThermalParameters& params,
                                            const std::vector<double>& neural_temps,
                                            const thermal_fem::MeshSolution& fem_sol,
                                            double neural_latency_us,
                                            double fem_latency_us) {
    std::ostringstream json;
    json << std::fixed << std::setprecision(6);
    json << "{\n";
    json << "  \"status\": \"ok\",\n";
    json << "  \"service\": \"Neural Network Physics Surrogate Prediction\",\n";
    json << "  \"parameters\": {\n";
    json << "    \"conductivity\": " << params.conductivity << ",\n";
    json << "    \"heat_generation\": " << params.heat_generation << ",\n";
    json << "    \"t_left\": " << params.t_left << ",\n";
    json << "    \"t_right\": " << params.t_right << ",\n";
    json << "    \"units\": {\n";
    json << "      \"conductivity\": \"W/(m K)\",\n";
    json << "      \"heat_generation\": \"W/m^3\",\n";
    json << "      \"temperature\": \"°C\"\n";
    json << "    }\n";
    json << "  },\n";
    json << "  \"prediction\": {\n";
    json << "    \"node_count\": " << neural_temps.size() << ",\n";

    json << "    \"x_coordinates_m\": [";
    for (size_t i = 0; i < fem_sol.nodes.size(); ++i) {
        if (i > 0) json << ", ";
        json << fem_sol.nodes[i].x_m;
    }
    json << "],\n";

    json << "    \"neural_temperatures\": [";
    for (size_t i = 0; i < neural_temps.size(); ++i) {
        if (i > 0) json << ", ";
        json << neural_temps[i];
    }
    json << "],\n";

    json << "    \"fem_temperatures\": [";
    for (size_t i = 0; i < fem_sol.nodes.size(); ++i) {
        if (i > 0) json << ", ";
        json << fem_sol.nodes[i].t_fem;
    }
    json << "],\n";

    double max_err = 0.0;
    double sum_err = 0.0;
    json << "    \"absolute_errors_c\": [";
    for (size_t i = 0; i < neural_temps.size(); ++i) {
        if (i > 0) json << ", ";
        double err = std::abs(neural_temps[i] - fem_sol.nodes[i].t_fem);
        json << err;
        max_err = std::max(max_err, err);
        sum_err += err;
    }
    json << "],\n";
    double mean_err = neural_temps.empty() ? 0.0 : (sum_err / static_cast<double>(neural_temps.size()));

    json << "    \"max_error_c\": " << max_err << ",\n";
    json << "    \"mean_error_c\": " << mean_err << ",\n";
    json << "    \"neural_latency_us\": " << neural_latency_us << ",\n";
    json << "    \"fem_latency_us\": " << fem_latency_us << ",\n";
    double speedup = neural_latency_us > 1.0e-6 ? (fem_latency_us / neural_latency_us) : 1.0;
    json << "    \"speedup_ratio\": " << speedup << "\n";
    json << "  }\n";
    json << "}\n";
    return json.str();
}

std::string neural_status_response_to_json(const NeuralModelManager& manager) {
    std::ostringstream json;
    json << std::fixed << std::setprecision(6);
    json << "{\n";
    json << "  \"status\": \"ok\",\n";
    json << "  \"service\": \"Neural Network Physics Surrogate Status\",\n";
    json << "  \"is_trained\": " << (manager.is_trained() ? "true" : "false") << ",\n";
    json << "  \"is_training\": " << (manager.is_training() ? "true" : "false") << ",\n";
    json << "  \"status_description\": \"" << manager.get_status_description() << "\",\n";
    json << "  \"architecture\": {\n";
    json << "    \"input_dim\": 4,\n";
    json << "    \"hidden_dims\": [32, 32],\n";
    json << "    \"output_dim\": 41,\n";
    json << "    \"hidden_activation\": \"ReLU\",\n";
    json << "    \"output_activation\": \"Linear\"\n";
    json << "  },\n";
    json << "  \"supported_ranges\": {\n";
    json << "    \"conductivity\": {\"min\": 5.0, \"max\": 50.0, \"unit\": \"W/(m K)\"},\n";
    json << "    \"heat_generation\": {\"min\": 0.0, \"max\": 25000.0, \"unit\": \"W/m^3\"},\n";
    json << "    \"t_left\": {\"min\": 20.0, \"max\": 150.0, \"unit\": \"°C\"},\n";
    json << "    \"t_right\": {\"min\": 10.0, \"max\": 80.0, \"unit\": \"°C\"}\n";
    json << "  },\n";
    json << "  \"has_metrics\": " << (manager.has_metrics() ? "true" : "false");
    if (manager.has_metrics()) {
        const auto& m = manager.get_last_metrics();
        const auto& h = manager.get_last_history();
        json << ",\n";
        json << "  \"last_training\": {\n";
        json << "    \"train_samples\": " << manager.get_train_count() << ",\n";
        json << "    \"val_samples\": " << manager.get_val_count() << ",\n";
        json << "    \"training_time_ms\": " << h.training_time_ms << ",\n";
        json << "    \"initial_loss\": " << h.initial_loss << ",\n";
        json << "    \"final_loss\": " << h.final_loss << "\n";
        json << "  },\n";
        json << "  \"last_metrics\": {\n";
        json << "    \"mae_c\": " << m.mae_c << ",\n";
        json << "    \"rmse_c\": " << m.rmse_c << ",\n";
        json << "    \"max_error_c\": " << m.max_error_c << ",\n";
        json << "    \"mean_relative_error_pct\": " << m.mean_relative_error_pct << ",\n";
        json << "    \"r_squared\": " << m.r_squared << ",\n";
        json << "    \"avg_latency_us\": " << m.avg_latency_us << "\n";
        json << "  }\n";
    } else {
        json << "\n";
    }
    json << "}\n";
    return json.str();
}

} // namespace neural
} // namespace workbench
