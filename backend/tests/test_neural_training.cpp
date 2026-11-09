// ============================================================================
// Unified Engineering Workbench - Neural Physics Training Pipeline Unit Tests
//
// Purpose: Validates:
//          - Deterministic generation of physical thermal problems using Thermal FEM
//          - Safe feature normalization with zero-range protection
//          - Strict train/validation dataset separation
//          - Loss reduction over training epochs (convergence)
//          - Unseen validation accuracy evaluation (MAE, RMSE, Max Error, Relative %)
//          - Empirical latency comparison between FEM solver and Neural Surrogate
// ============================================================================

#include "neural_training.hpp"
#include "thermal_fem.hpp"

#include <iostream>
#include <iomanip>
#include <cassert>
#include <cmath>

using namespace workbench::neural;

// 1. Valid FEM dataset generation
void test_dataset_generation() {
    ThermalParameterRange range;
    range.elements = 40; // 41 nodes

    auto dataset = generate_fem_dataset(25, 10, 42, range);

    assert(dataset.train_samples.size() == 25);
    assert(dataset.val_samples.size() == 10);
    assert(dataset.scalers.is_valid);
    assert(dataset.scalers.input_scalers.size() == 4);
    assert(dataset.scalers.output_scalers.size() == 41);

    for (const auto& sample : dataset.train_samples) {
        assert(sample.inputs.size() == 4);
        assert(sample.targets.size() == 41);

        // Physical bounds checks
        assert(sample.inputs[0] >= range.k_min && sample.inputs[0] <= range.k_max);
        assert(sample.inputs[1] >= range.q_min && sample.inputs[1] <= range.q_max);
        assert(sample.inputs[2] >= range.t_left_min && sample.inputs[2] <= range.t_left_max);
        assert(sample.inputs[3] >= range.t_right_min && sample.inputs[3] <= range.t_right_max);

        // Boundary condition checks (FEM Dirichlet BCs)
        assert(std::abs(sample.targets.front() - sample.inputs[2]) < 1.0e-6);
        assert(std::abs(sample.targets.back() - sample.inputs[3]) < 1.0e-6);

        for (double t : sample.targets) {
            assert(!std::isnan(t) && !std::isinf(t));
        }
    }

    std::cout << "  [PASS] Test 1: FEM dataset generation and physical boundary conditions verified.\n";
}

// 2. Safe feature scaling and zero-division protection
void test_safe_scaling() {
    FeatureScaler normal_scaler;
    normal_scaler.min_val = 10.0;
    normal_scaler.max_val = 50.0;

    double norm_val = normal_scaler.normalize(30.0);
    assert(std::abs(norm_val - 0.5) < 1.0e-9);
    assert(std::abs(normal_scaler.denormalize(norm_val) - 30.0) < 1.0e-9);

    // Degenerate scaler where min == max (zero-range)
    FeatureScaler zero_range_scaler;
    zero_range_scaler.min_val = 100.0;
    zero_range_scaler.max_val = 100.0;

    double safe_norm = zero_range_scaler.normalize(100.0);
    assert(!std::isnan(safe_norm) && !std::isinf(safe_norm));
    assert(safe_norm == 0.0);

    std::cout << "  [PASS] Test 2: Safe feature scaling and zero-range protection verified.\n";
}

// 3. Dataset split separation
void test_dataset_separation() {
    auto dataset = generate_fem_dataset(20, 10, 1234);

    assert(dataset.train_samples.size() == 20);
    assert(dataset.val_samples.size() == 10);

    // Verify samples across splits have different parameter values
    for (size_t tr = 0; tr < dataset.train_samples.size(); ++tr) {
        for (size_t va = 0; va < dataset.val_samples.size(); ++va) {
            double diff_k = std::abs(dataset.train_samples[tr].inputs[0] - dataset.val_samples[va].inputs[0]);
            double diff_q = std::abs(dataset.train_samples[tr].inputs[1] - dataset.val_samples[va].inputs[1]);
            assert(diff_k > 1.0e-9 || diff_q > 1.0e-9);
        }
    }

    std::cout << "  [PASS] Test 3: Training and validation sample independence verified.\n";
}

// 4. Training loss reduction and convergence
void test_training_loss_reduction() {
    auto dataset = generate_fem_dataset(80, 20, 42);

    NeuralSurrogate model;
    TrainingConfig config;
    config.epochs = 200;
    config.batch_size = 16;
    config.learning_rate = 0.005;
    config.seed = 42;

    auto history = train_surrogate_model(model, dataset, config);

    assert(history.epoch_losses.size() == 200);
    assert(history.initial_loss > 0.0);
    assert(history.final_loss < history.initial_loss);

    // Loss should reduce significantly (at least 80% reduction)
    assert(history.final_loss < history.initial_loss * 0.20);
    assert(model.is_trained());
    assert(model.has_scalers());

    std::cout << "  [PASS] Test 4: Training loss reduced successfully from "
              << history.initial_loss << " to " << history.final_loss
              << " (" << std::fixed << std::setprecision(1)
              << ((1.0 - history.final_loss / history.initial_loss) * 100.0)
              << "% loss reduction in " << history.training_time_ms << " ms).\n";
}

// 5. Unseen validation set evaluation metrics
void test_validation_evaluation() {
    auto dataset = generate_fem_dataset(160, 40, 42);

    NeuralSurrogate model;
    TrainingConfig config;
    config.epochs = 250;
    config.batch_size = 16;
    config.learning_rate = 0.005;
    config.seed = 42;

    auto history = train_surrogate_model(model, dataset, config);
    (void)history;

    auto metrics = evaluate_model(model, dataset.val_samples);

    assert(metrics.evaluated_samples == 40);
    assert(!std::isnan(metrics.mae_c) && metrics.mae_c >= 0.0);
    assert(!std::isnan(metrics.rmse_c) && metrics.rmse_c >= 0.0);
    assert(!std::isnan(metrics.max_error_c) && metrics.max_error_c >= 0.0);
    assert(!std::isnan(metrics.mean_relative_error_pct) && metrics.mean_relative_error_pct >= 0.0);
    assert(metrics.r_squared > 0.85); // Model should capture the bulk of the variance

    std::cout << "  [PASS] Test 5: Validation metrics on 40 unseen cases:\n"
              << "         - MAE:           " << std::setprecision(3) << metrics.mae_c << " °C\n"
              << "         - RMSE:          " << std::setprecision(3) << metrics.rmse_c << " °C\n"
              << "         - Max Error:     " << std::setprecision(3) << metrics.max_error_c << " °C\n"
              << "         - Rel Error:     " << std::setprecision(2) << metrics.mean_relative_error_pct << " %\n"
              << "         - R^2 Score:     " << std::setprecision(4) << metrics.r_squared << "\n"
              << "         - Latency/sample:" << std::setprecision(1) << metrics.avg_latency_us << " μs\n";
}

// 6. Latency comparison between FEM solver and Neural Surrogate
void test_latency_benchmarking() {
    auto dataset = generate_fem_dataset(50, 20, 42);

    NeuralSurrogate model;
    TrainingConfig config;
    config.epochs = 50;
    config.seed = 42;
    train_surrogate_model(model, dataset, config);

    auto comp = compare_latencies(model, dataset.val_samples, 10);

    assert(comp.test_cases == 20);
    assert(comp.repetitions_per_case == 10);
    assert(comp.fem_avg_latency_us > 0.0);
    assert(comp.neural_avg_latency_us > 0.0);

    std::cout << "  [PASS] Test 6: Latency benchmark on " << comp.test_cases << " cases (10 reps each):\n"
              << "         - FEM Solver latency:   " << std::setprecision(2) << comp.fem_avg_latency_us << " μs\n"
              << "         - Neural latency:       " << std::setprecision(2) << comp.neural_avg_latency_us << " μs\n"
              << "         - Measured ratio:       " << std::setprecision(2) << comp.speedup_ratio << "x\n";
}

int main() {
    std::cout << "====================================================\n";
    std::cout << "Unified Engineering Workbench - Neural Training Tests\n";
    std::cout << "====================================================\n";

    test_dataset_generation();
    test_safe_scaling();
    test_dataset_separation();
    test_training_loss_reduction();
    test_validation_evaluation();
    test_latency_benchmarking();

    std::cout << "====================================================\n";
    std::cout << "All Neural Training unit tests passed successfully!\n";
    std::cout << "====================================================\n";
    return 0;
}
