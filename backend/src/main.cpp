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
