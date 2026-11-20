// ============================================================================
// Unified Engineering Workbench - Backend Server Entry Point
// 
// Purpose: Minimal C++17 backend exposing local HTTP endpoints for the React UI.
// ============================================================================

#include "httplib.hpp"
#include "stl_parser.hpp"
#include "csv_parser.hpp"
#include "thermal_fem.hpp"
#include "parallel_benchmark.hpp"
#include "hardware_info.hpp"
#include "neural_training.hpp"
#include "embedded_workbench.hpp"
#include "scalar_backprop.hpp"
#include <iostream>
#include <csignal>
#include <memory>

static std::unique_ptr<workbench::http::Server> g_server;

void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\n[Backend] Shutdown signal received. Stopping server...\n";
        if (g_server) {
            g_server->stop();
        }
    }
}

int main(int argc, char* argv[]) {
    // Port can optionally be passed as the first command line argument
    int port = 8080;
    if (argc > 1) {
        try {
            port = std::stoi(argv[1]);
        } catch (...) {
            std::cerr << "[Backend] Warning: Invalid port argument. Defaulting to 8080.\n";
        }
    }

    std::cout << "========================================================\n";
    std::cout << "   Unified Engineering Workbench - C++17 Core Engine     \n";
    std::cout << "========================================================" << std::endl;
    std::cout << "[Backend] Initializing C++ backend engine..." << std::endl;
    std::cout << "[Backend] C++ Standard Version: " << __cplusplus << std::endl;

    g_server = std::make_unique<workbench::http::Server>();

    // Register signal handlers for clean exit on Ctrl+C
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    // Health Check Endpoint: GET /api/health
    g_server->Get("/api/health", [](const workbench::http::Request& /*req*/, workbench::http::Response& res) {
        std::cout << "[Backend] Handling GET /api/health request" << std::endl;
        std::string json_body = 
            "{\n"
            "  \"status\": \"ok\",\n"
            "  \"service\": \"Unified Engineering Workbench Backend\",\n"
            "  \"version\": \"0.1.0\",\n"
            "  \"cpp_standard\": " + std::to_string(__cplusplus) + ",\n"
            "  \"compiler\": \"GCC " + std::to_string(__GNUC__) + "." + std::to_string(__GNUC_MINOR__) + "." + std::to_string(__GNUC_PATCHLEVEL__) + "\"\n"
            "}";

        res.status = 200;
        res.set_content(json_body, "application/json");
    });

    std::cout << "[Backend] Registered endpoint: GET /api/health" << std::endl;

    // ASCII STL Geometry Parsing Endpoint: POST /api/geometry/stl
    g_server->Post("/api/geometry/stl", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::cout << "[Backend] Handling POST /api/geometry/stl (" << req.body.size() << " bytes)" << std::endl;

        if (req.body.empty()) {
            res.status = 400;
            res.set_content("{\"status\":\"error\",\"error\":\"Empty request body. Please upload an ASCII STL file.\"}", "application/json");
            return;
        }

        auto parse_res = workbench::geometry::parse_ascii_stl(req.body);
        if (parse_res.success) {
            std::cout << "[Backend] Parsed STL model '" << parse_res.model.name 
                      << "' with " << parse_res.model.triangle_count << " triangles" << std::endl;
            std::string json_response = workbench::geometry::stl_to_json(parse_res.model);
            res.status = 200;
            res.set_content(json_response, "application/json");
        } else {
            std::cout << "[Backend] STL parse validation failed: " << parse_res.error << std::endl;
            res.status = 400;
            std::string escaped_err;
            for (char c : parse_res.error) {
                if (c == '"') escaped_err += "\\\"";
                else if (c == '\\') escaped_err += "\\\\";
                else escaped_err += c;
            }
            res.set_content("{\"status\":\"error\",\"error\":\"" + escaped_err + "\"}", "application/json");
        }
    });

    std::cout << "[Backend] Registered endpoint: POST /api/geometry/stl" << std::endl;

    // Temperature CSV Parsing Endpoint: POST /api/geometry/temperature-csv
    g_server->Post("/api/geometry/temperature-csv", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::cout << "[Backend] Handling POST /api/geometry/temperature-csv ("
                  << req.body.size() << " bytes)" << std::endl;

        if (req.body.empty()) {
            res.status = 400;
            res.set_content(
                "{\"status\":\"error\",\"error\":\"Empty request body. Please upload a CSV file.\"}",
                "application/json");
            return;
        }

        auto parse_res = workbench::thermal::parse_temperature_csv(req.body);
        if (parse_res.success) {
            std::cout << "[Backend] Parsed temperature CSV with "
                      << parse_res.node_count << " nodes" << std::endl;
            std::string json_response = workbench::thermal::csv_to_json(parse_res);
            res.status = 200;
            res.set_content(json_response, "application/json");
        } else {
            std::cout << "[Backend] CSV parse validation failed: " << parse_res.error << std::endl;
            res.status = 400;
            // Escape error string for JSON
            std::string escaped_err;
            for (char c : parse_res.error) {
                if (c == '"')  escaped_err += "\\\"";
                else if (c == '\\') escaped_err += "\\\\";
                else if (c == '\n') escaped_err += "\\n";
                else if (c == '\r') escaped_err += "\\r";
                else escaped_err += c;
            }
            res.set_content(
                "{\"status\":\"error\",\"error\":\"" + escaped_err + "\"}",
                "application/json");
        }
    });

    std::cout << "[Backend] Registered endpoint: POST /api/geometry/temperature-csv" << std::endl;

    // 1D Steady-State Thermal FEM Solver Endpoint: POST /api/thermal/solve
    g_server->Post("/api/thermal/solve", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::cout << "[Backend] Handling POST /api/thermal/solve (" << req.body.size() << " bytes)" << std::endl;

        workbench::thermal_fem::ThermalParameters params;
        std::string parse_err;

        // Parse optional JSON body (defaults apply if body is empty or `{}`)
        if (!req.body.empty()) {
            if (!workbench::thermal_fem::parse_config_json(req.body, params, parse_err)) {
                std::cout << "[Backend] Thermal config JSON parse error: " << parse_err << std::endl;
                res.status = 400;
                std::string escaped_err;
                for (char c : parse_err) {
                    if (c == '"') escaped_err += "\\\"";
                    else if (c == '\\') escaped_err += "\\\\";
                    else if (c == '\n') escaped_err += "\\n";
                    else if (c == '\r') escaped_err += "\\r";
                    else escaped_err += c;
                }
                res.set_content("{\"status\":\"error\",\"error\":\"" + escaped_err + "\"}", "application/json");
                return;
            }
        }

        // Validate physical parameters
        std::string param_err = workbench::thermal_fem::validate_parameters(params);
        if (!param_err.empty()) {
            std::cout << "[Backend] Thermal parameter validation error: " << param_err << std::endl;
            res.status = 400;
            std::string escaped_err;
            for (char c : param_err) {
                if (c == '"') escaped_err += "\\\"";
                else if (c == '\\') escaped_err += "\\\\";
                else if (c == '\n') escaped_err += "\\n";
                else if (c == '\r') escaped_err += "\\r";
                else escaped_err += c;
            }
            res.set_content("{\"status\":\"error\",\"error\":\"" + escaped_err + "\"}", "application/json");
            return;
        }

        // Execute 1D FEM solver and convergence study
        auto result = workbench::thermal_fem::solve_thermal_problem(params);
        if (result.success) {
            std::cout << "[Backend] Successfully solved 1D thermal FEM (mesh=" 
                      << result.selected_solution.element_count << " elements, max_err="
                      << result.selected_solution.max_absolute_error_C << " °C)" << std::endl;
            std::string json_response = workbench::thermal_fem::solver_result_to_json(result);
            res.status = 200;
            res.set_content(json_response, "application/json");
        } else {
            std::cout << "[Backend] Solver execution error: " << result.error_message << std::endl;
            res.status = 500;
            std::string json_response = workbench::thermal_fem::solver_result_to_json(result);
            res.set_content(json_response, "application/json");
        }
    });

    std::cout << "[Backend] Registered endpoint: POST /api/thermal/solve" << std::endl;

    // Multicore Performance Benchmark Endpoint: POST /api/performance/benchmark
    g_server->Post("/api/performance/benchmark", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::cout << "[Backend] Handling POST /api/performance/benchmark (" << req.body.size() << " bytes)" << std::endl;

        workbench::benchmark::BenchmarkConfig config;
        std::string parse_err;

        // Parse optional JSON body (defaults apply if body is empty or `{}`)
        if (!req.body.empty()) {
            if (!workbench::benchmark::parse_benchmark_json(req.body, config, parse_err)) {
                std::cout << "[Backend] Benchmark config JSON parse error: " << parse_err << std::endl;
                res.status = 400;
                std::string escaped_err;
                for (char c : parse_err) {
                    if (c == '"') escaped_err += "\\\"";
                    else if (c == '\\') escaped_err += "\\\\";
                    else if (c == '\n') escaped_err += "\\n";
                    else if (c == '\r') escaped_err += "\\r";
                    else escaped_err += c;
                }
                res.set_content("{\"status\":\"error\",\"error\":\"" + escaped_err + "\"}", "application/json");
                return;
            }
        }

        // Validate benchmark parameters
        std::string param_err = workbench::benchmark::validate_benchmark_config(config);
        if (!param_err.empty()) {
            std::cout << "[Backend] Benchmark parameter validation error: " << param_err << std::endl;
            res.status = 400;
            std::string escaped_err;
            for (char c : param_err) {
                if (c == '"') escaped_err += "\\\"";
                else if (c == '\\') escaped_err += "\\\\";
                else if (c == '\n') escaped_err += "\\n";
                else if (c == '\r') escaped_err += "\\r";
                else escaped_err += c;
            }
            res.set_content("{\"status\":\"error\",\"error\":\"" + escaped_err + "\"}", "application/json");
            return;
        }

        // Execute benchmark
        auto result = workbench::benchmark::execute_benchmark(config);
        std::string json_response = workbench::benchmark::benchmark_result_to_json(result);
        if (result.success) {
            std::cout << "[Backend] Multicore benchmark completed successfully (verified: " 
                      << (result.verification.passed ? "YES" : "NO") << ", max_diff="
                      << result.verification.max_temperature_diff_C << " °C)" << std::endl;
            res.status = 200;
        } else {
            std::cout << "[Backend] Multicore benchmark failed: " << result.error_message << std::endl;
            res.status = 500;
        }
        res.set_content(json_response, "application/json");
    });

    std::cout << "[Backend] Registered endpoint: POST /api/performance/benchmark" << std::endl;

    // Hardware Capability Detection Endpoint: GET /api/hardware/info
    g_server->Get("/api/hardware/info", [](const workbench::http::Request& /*req*/, workbench::http::Response& res) {
        std::cout << "[Backend] Handling GET /api/hardware/info request" << std::endl;
        auto hw_info = workbench::hardware::detect_cpu_hardware_info();
        std::string json_body = workbench::hardware::cpu_hardware_info_to_json(hw_info);
        res.status = 200;
        res.set_content(json_body, "application/json");
    });

    std::cout << "[Backend] Registered endpoint: GET /api/hardware/info" << std::endl;

    // Cache & Memory Access Benchmark Endpoint: POST /api/hardware/benchmark
    g_server->Post("/api/hardware/benchmark", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::cout << "[Backend] Handling POST /api/hardware/benchmark (" << req.body.size() << " bytes)" << std::endl;

        workbench::hardware::CacheBenchmarkConfig config;
        std::string parse_err;

        if (!req.body.empty()) {
            if (!workbench::hardware::parse_cache_benchmark_json(req.body, config, parse_err)) {
                std::cout << "[Backend] Cache benchmark JSON parse error: " << parse_err << std::endl;
                res.status = 400;
                std::string escaped_err;
                for (char c : parse_err) {
                    if (c == '"') escaped_err += "\\\"";
                    else if (c == '\\') escaped_err += "\\\\";
                    else if (c == '\n') escaped_err += "\\n";
                    else if (c == '\r') escaped_err += "\\r";
                    else escaped_err += c;
                }
                res.set_content("{\"status\":\"error\",\"error\":\"" + escaped_err + "\"}", "application/json");
                return;
            }
        }

        std::string val_err = workbench::hardware::validate_cache_benchmark_config(config);
        if (!val_err.empty()) {
            std::cout << "[Backend] Cache benchmark validation error: " << val_err << std::endl;
            res.status = 400;
            std::string escaped_err;
            for (char c : val_err) {
                if (c == '"') escaped_err += "\\\"";
                else if (c == '\\') escaped_err += "\\\\";
                else if (c == '\n') escaped_err += "\\n";
                else if (c == '\r') escaped_err += "\\r";
                else escaped_err += c;
            }
            res.set_content("{\"status\":\"error\",\"error\":\"" + escaped_err + "\"}", "application/json");
            return;
        }

        auto result = workbench::hardware::execute_cache_benchmark(config);
        std::string json_response = workbench::hardware::cache_benchmark_result_to_json(result);
        if (result.success) {
            std::cout << "[Backend] Cache benchmark completed successfully (" 
                      << result.stride_results.size() << " strides, " << config.buffer_size_mb << " MB)" << std::endl;
            res.status = 200;
        } else {
            std::cout << "[Backend] Cache benchmark execution failed: " << result.error_message << std::endl;
            res.status = 500;
        }
        res.set_content(json_response, "application/json");
    });

    std::cout << "[Backend] Registered endpoint: POST /api/hardware/benchmark" << std::endl;

    // Neural Network Physics Surrogate Status: GET /api/neural/status
    g_server->Get("/api/neural/status", [](const workbench::http::Request& /*req*/, workbench::http::Response& res) {
        std::cout << "[Backend] Handling GET /api/neural/status request" << std::endl;
        std::string json_body = workbench::neural::neural_status_response_to_json(workbench::neural::NeuralModelManager::instance());
        res.status = 200;
        res.set_content(json_body, "application/json");
    });

    std::cout << "[Backend] Registered endpoint: GET /api/neural/status" << std::endl;

    // Neural Network Physics Surrogate Training: POST /api/neural/train
    g_server->Post("/api/neural/train", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::cout << "[Backend] Handling POST /api/neural/train (" << req.body.size() << " bytes)" << std::endl;

        workbench::neural::TrainingConfig config;
        int train_count = 160;
        int val_count = 40;
        std::string parse_err;

        if (!workbench::neural::parse_neural_train_json(req.body, config, train_count, val_count, parse_err)) {
            std::cout << "[Backend] Neural train JSON parse error: " << parse_err << std::endl;
            res.status = 400;
            std::string escaped_err;
            for (char c : parse_err) {
                if (c == '"') escaped_err += "\\\"";
                else if (c == '\\') escaped_err += "\\\\";
                else escaped_err += c;
            }
            res.set_content("{\"status\":\"error\",\"error\":\"" + escaped_err + "\"}", "application/json");
            return;
        }

        workbench::neural::TrainingHistory history;
        workbench::neural::EvaluationMetrics metrics;
        std::string train_err;

        bool ok = workbench::neural::NeuralModelManager::instance().train(
            config, train_count, val_count, history, metrics, train_err
        );

        if (ok) {
            std::cout << "[Backend] Neural surrogate training completed (MAE=" << metrics.mae_c
                      << " °C, R2=" << metrics.r_squared << ", time=" << history.training_time_ms << " ms)" << std::endl;
            std::string json_response = workbench::neural::neural_train_response_to_json(
                history, metrics, train_count, val_count
            );
            res.status = 200;
            res.set_content(json_response, "application/json");
        } else {
            std::cout << "[Backend] Neural surrogate training failed: " << train_err << std::endl;
            res.status = 500;
            std::string escaped_err;
            for (char c : train_err) {
                if (c == '"') escaped_err += "\\\"";
                else if (c == '\\') escaped_err += "\\\\";
                else escaped_err += c;
            }
            res.set_content("{\"status\":\"error\",\"error\":\"" + escaped_err + "\"}", "application/json");
        }
    });

    std::cout << "[Backend] Registered endpoint: POST /api/neural/train" << std::endl;

    // Neural Network Physics Surrogate Prediction: POST /api/neural/predict
    g_server->Post("/api/neural/predict", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::cout << "[Backend] Handling POST /api/neural/predict (" << req.body.size() << " bytes)" << std::endl;

        if (!workbench::neural::NeuralModelManager::instance().is_trained()) {
            res.status = 400;
            res.set_content("{\"status\":\"error\",\"error\":\"Neural surrogate model has not been trained yet. Please call POST /api/neural/train first.\"}", "application/json");
            return;
        }

        workbench::thermal_fem::ThermalParameters params;
        std::string parse_err;

        if (!workbench::neural::parse_neural_predict_json(req.body, params, parse_err)) {
            std::cout << "[Backend] Neural predict JSON parse error: " << parse_err << std::endl;
            res.status = 400;
            std::string escaped_err;
            for (char c : parse_err) {
                if (c == '"') escaped_err += "\\\"";
                else if (c == '\\') escaped_err += "\\\\";
                else escaped_err += c;
            }
            res.set_content("{\"status\":\"error\",\"error\":\"" + escaped_err + "\"}", "application/json");
            return;
        }

        double neural_latency_us = 0.0;
        std::string pred_err;
        auto pred = workbench::neural::NeuralModelManager::instance().predict_physical(
            {params.conductivity, params.heat_generation, params.t_left, params.t_right},
            neural_latency_us,
            pred_err
        );

        if (!pred.success) {
            std::cout << "[Backend] Neural inference error: " << pred_err << std::endl;
            res.status = 400;
            std::string escaped_err;
            for (char c : pred_err) {
                if (c == '"') escaped_err += "\\\"";
                else if (c == '\\') escaped_err += "\\\\";
                else escaped_err += c;
            }
            res.set_content("{\"status\":\"error\",\"error\":\"" + escaped_err + "\"}", "application/json");
            return;
        }

        // Run FEM solver to compare accuracy and speed
        auto t_fem_start = std::chrono::steady_clock::now();
        auto fem_sol = workbench::thermal_fem::solve_1d_fem(params, 40);
        auto t_fem_end = std::chrono::steady_clock::now();
        double fem_latency_us = std::chrono::duration<double, std::micro>(t_fem_end - t_fem_start).count();

        std::string json_response = workbench::neural::neural_predict_response_to_json(
            params, pred.output, fem_sol, neural_latency_us, fem_latency_us
        );

        res.status = 200;
        res.set_content(json_response, "application/json");
    });

    std::cout << "[Backend] Registered endpoint: POST /api/neural/predict" << std::endl;

    // Task E: Register Embedded System Integration Mock Adapter REST API routes
    workbench::embedded::register_embedded_routes(*g_server);
    std::cout << "[Backend] Registered embedded workbench endpoints: /api/embedded/*" << std::endl;

    // Task F: Register Scalar Backpropagation REST API route: POST /api/neural/scalar-backprop
    workbench::scalar_backprop::register_scalar_backprop_routes(*g_server);
    std::cout << "[Backend] Registered scalar backprop endpoint: POST /api/neural/scalar-backprop" << std::endl;

    std::cout << "[Backend] Starting HTTP listener on http://127.0.0.1:" << port << std::endl;
    std::cout << "[Backend] Press Ctrl+C to terminate backend." << std::endl;

    bool success = g_server->listen("127.0.0.1", port);
    if (!success) {
        std::cerr << "[Backend] Fatal: Failed to start HTTP server on port " << port << "\n";
        return 1;
    }

    std::cout << "[Backend] Server exited cleanly.\n";
    return 0;
}
