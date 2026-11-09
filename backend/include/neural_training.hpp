// ============================================================================
// Unified Engineering Workbench - Neural Physics Training Pipeline Header
//
// Purpose: Declares physics-informed training, calibration, and evaluation
//          routines for the Neural Network Physics Surrogate (Task F).
//
// Features:
//   - Parameterized generation of valid thermal problems using Thermal FEM solver
//   - Safe feature normalization with division-by-zero protection
//   - Deterministic dataset generation with separate train and validation splits
//   - Backpropagation with Adam optimization in standard C++17
//   - Comprehensive accuracy metrics (MAE, RMSE, Max Error, Relative Error %, R^2)
//   - High-precision latency benchmarking comparing FEM solver and Neural Surrogate
//   - Thread-safe NeuralModelManager singleton for REST API integration
//   - JSON parsing and serialization helpers for API endpoints
// ============================================================================

#ifndef WORKBENCH_NEURAL_TRAINING_HPP
#define WORKBENCH_NEURAL_TRAINING_HPP

#include "neural_surrogate.hpp"
#include "thermal_fem.hpp"

#include <vector>
#include <string>
#include <cstdint>
#include <mutex>
#include <memory>

namespace workbench {
namespace neural {

// Physical parameter sampling bounds for dataset generation
struct ThermalParameterRange {
    double k_min = 5.0;            // Minimum thermal conductivity [W/(m K)]
    double k_max = 50.0;           // Maximum thermal conductivity [W/(m K)]
    double q_min = 0.0;            // Minimum volumetric heat gen [W/m^3]
    double q_max = 25000.0;        // Maximum volumetric heat gen [W/m^3]
    double t_left_min = 20.0;      // Minimum left boundary temp [°C]
    double t_left_max = 150.0;     // Maximum left boundary temp [°C]
    double t_right_min = 10.0;     // Minimum right boundary temp [°C]
    double t_right_max = 80.0;     // Maximum right boundary temp [°C]
    double length = 1.0;           // Rod length L [m]
    double area = 1.0e-4;          // Cross-sectional area A [m^2]
    int elements = 40;             // Number of FEM elements (41 nodes)
};

// A single thermal problem instance with its true FEM solution
struct ThermalSample {
    thermal_fem::ThermalParameters params;
    std::vector<double> inputs;    // [k, q, T_left, T_right]
    std::vector<double> targets;   // 41 nodal temperatures [T_0 ... T_40] in °C
};

// Complete dataset split into training and validation partitions
struct ThermalDataset {
    std::vector<ThermalSample> train_samples;
    std::vector<ThermalSample> val_samples;
    DatasetScalers scalers;
    double generation_time_ms = 0.0;
};

// Hyperparameters for the training loop
struct TrainingConfig {
    int epochs = 300;              // Total passes through training dataset
    int batch_size = 16;           // Mini-batch size
    double learning_rate = 0.005;  // Initial Adam learning rate alpha
    double beta1 = 0.9;            // First moment exponential decay
    double beta2 = 0.999;          // Second moment exponential decay
    double epsilon = 1.0e-8;       // Numerical stability epsilon
    uint32_t seed = 42;            // Deterministic random seed
};

// Record of training progress and loss reduction
struct TrainingHistory {
    std::vector<double> epoch_losses;
    double initial_loss = 0.0;
    double final_loss = 0.0;
    double training_time_ms = 0.0;
    bool converged = false;
};

// Evaluation accuracy metrics computed against true FEM solutions
struct EvaluationMetrics {
    double mae_c = 0.0;                   // Mean Absolute Error [°C]
    double rmse_c = 0.0;                  // Root Mean Squared Error [°C]
    double max_error_c = 0.0;             // Maximum Absolute Error [°C]
    double mean_relative_error_pct = 0.0; // Mean Relative Error [%]
    double r_squared = 0.0;               // Coefficient of determination R^2
    int evaluated_samples = 0;            // Number of test cases evaluated
    double total_eval_time_us = 0.0;      // Total evaluation duration [μs]
    double avg_latency_us = 0.0;          // Average inference latency per sample [μs]
};

// Direct latency benchmark comparison between FEM solver and Neural Surrogate
struct LatencyComparison {
    double fem_avg_latency_us = 0.0;      // Average time for FEM solver [μs]
    double neural_avg_latency_us = 0.0;   // Average time for Neural Surrogate [μs]
    double speedup_ratio = 0.0;           // fem_avg_latency_us / neural_avg_latency_us
    int test_cases = 0;                   // Number of distinct cases tested
    int repetitions_per_case = 0;         // Repetitions per case for averaging
};

// Generates a dataset of physical problems solved with the real Thermal FEM solver
ThermalDataset generate_fem_dataset(int train_count = 200,
                                    int val_count = 50,
                                    uint32_t seed = 42,
                                    const ThermalParameterRange& range = ThermalParameterRange());

// Computes min-max scalers from training samples with zero-range protection
DatasetScalers compute_dataset_scalers(const std::vector<ThermalSample>& train_samples);

// Trains the NeuralSurrogate model using Backpropagation and Adam optimization
TrainingHistory train_surrogate_model(NeuralSurrogate& model,
                                     const ThermalDataset& dataset,
                                     const TrainingConfig& config = TrainingConfig());

// Evaluates surrogate model predictions against true FEM targets
EvaluationMetrics evaluate_model(const NeuralSurrogate& model,
                                const std::vector<ThermalSample>& test_samples);

// Measures and compares runtime latencies of FEM solver and Neural Surrogate
LatencyComparison compare_latencies(const NeuralSurrogate& model,
                                    const std::vector<ThermalSample>& test_samples,
                                    int repetitions = 5);

// ============================================================================
// Model Lifecycle Management (Singleton)
// ============================================================================
class NeuralModelManager {
public:
    static NeuralModelManager& instance();

    bool is_trained() const;
    bool is_training() const;
    std::string get_status_description() const;

    // Executes training in a thread-safe manner
    bool train(const TrainingConfig& config,
               int train_count,
               int val_count,
               TrainingHistory& out_history,
               EvaluationMetrics& out_metrics,
               std::string& out_error);

    // Executes prediction in a thread-safe manner on physical inputs
    PredictionResult predict_physical(const std::vector<double>& inputs,
                                      double& out_neural_latency_us,
                                      std::string& out_error) const;

    const NeuralSurrogate& get_model() const;
    const EvaluationMetrics& get_last_metrics() const;
    const TrainingHistory& get_last_history() const;
    int get_train_count() const;
    int get_val_count() const;
    bool has_metrics() const;

    // Resets model to untrained state (useful for test isolation)
    void reset();

private:
    NeuralModelManager();
    mutable std::mutex mutex_;
    NeuralSurrogate model_;
    bool is_training_ = false;
    bool has_metrics_ = false;
    int last_train_count_ = 0;
    int last_val_count_ = 0;
    EvaluationMetrics last_metrics_;
    TrainingHistory last_history_;
};

// ============================================================================
// REST API Serialization and Parsing Helpers
// ============================================================================

// Parses POST /api/neural/train JSON body
bool parse_neural_train_json(const std::string& json_str,
                             TrainingConfig& out_config,
                             int& out_train_count,
                             int& out_val_count,
                             std::string& out_error);

// Parses POST /api/neural/predict JSON body
bool parse_neural_predict_json(const std::string& json_str,
                               thermal_fem::ThermalParameters& out_params,
                               std::string& out_error);

// Serializes successful POST /api/neural/train response
std::string neural_train_response_to_json(const TrainingHistory& history,
                                          const EvaluationMetrics& metrics,
                                          int train_count,
                                          int val_count);

// Serializes successful POST /api/neural/predict response
std::string neural_predict_response_to_json(const thermal_fem::ThermalParameters& params,
                                            const std::vector<double>& neural_temps,
                                            const thermal_fem::MeshSolution& fem_sol,
                                            double neural_latency_us,
                                            double fem_latency_us);

// Serializes GET /api/neural/status response
std::string neural_status_response_to_json(const NeuralModelManager& manager);

} // namespace neural
} // namespace workbench

#endif // WORKBENCH_NEURAL_TRAINING_HPP
