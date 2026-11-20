// ============================================================================
// Unified Engineering Workbench - Scalar Backpropagation Module Implementation
// 
// PASS Science Works R&D Internship 2026–2027: Task F
// ============================================================================

#include "scalar_backprop.hpp"
#include "httplib.hpp"

#include <cmath>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>

namespace workbench {
namespace scalar_backprop {

// ============================================================================
// 1. Forward Propagation
//
// Equations:
//   z = w * x + b
//   h = tanh(z)
//   y_pred = v * h + c
//   L = 0.5 * (y_pred - y)^2
// ============================================================================
ForwardOutput forward_propagation(double x, double y, const Parameters& params) {
    ForwardOutput out;
    out.z = params.w * x + params.b;
    out.h = std::tanh(out.z);
    out.y_predicted = params.v * out.h + params.c;
    double diff = out.y_predicted - y;
    out.loss = 0.5 * diff * diff;
    return out;
}

// ============================================================================
// 2. Analytical Gradient Calculation
//
// Chain Rule:
//   dL/dy_predicted = (y_predicted - y)
//   dL/dc = dL/dy_predicted * 1 = (y_predicted - y)
//   dL/dv = dL/dy_predicted * h = (y_predicted - y) * h
//   dL/dh = dL/dy_predicted * v = (y_predicted - y) * v
//   dh/dz = 1 - tanh^2(z) = 1 - h^2
//   dL/dz = dL/dh * dh/dz = (y_predicted - y) * v * (1 - h^2)
//   dL/dw = dL/dz * (dz/dw) = dL/dz * x
//   dL/db = dL/dz * (dz/db) = dL/dz * 1
// ============================================================================
Gradients compute_analytical_gradients(double x, double y, const Parameters& params, const ForwardOutput& fwd) {
    Gradients g;
    double dL_dy_pred = fwd.y_predicted - y;
    g.dc = dL_dy_pred;
    g.dv = dL_dy_pred * fwd.h;
    double dh_dz = 1.0 - (fwd.h * fwd.h);
    double dL_dz = dL_dy_pred * params.v * dh_dz;
    g.dw = dL_dz * x;
    g.db = dL_dz;
    return g;
}

// ============================================================================
// 3. Central Finite-Difference Numerical Gradient Calculation
//
// Formulation:
//   dL/d_theta_num = ( L(theta + eps) - L(theta - eps) ) / (2 * eps)
// ============================================================================
Gradients compute_numerical_gradients(double x, double y, const Parameters& params, double epsilon) {
    Gradients num;
    double two_eps = 2.0 * epsilon;

    // Gradient with respect to w
    {
        Parameters p_plus = params;
        Parameters p_minus = params;
        p_plus.w += epsilon;
        p_minus.w -= epsilon;
        double l_plus = forward_propagation(x, y, p_plus).loss;
        double l_minus = forward_propagation(x, y, p_minus).loss;
        num.dw = (l_plus - l_minus) / two_eps;
    }

    // Gradient with respect to b
    {
        Parameters p_plus = params;
        Parameters p_minus = params;
        p_plus.b += epsilon;
        p_minus.b -= epsilon;
        double l_plus = forward_propagation(x, y, p_plus).loss;
        double l_minus = forward_propagation(x, y, p_minus).loss;
        num.db = (l_plus - l_minus) / two_eps;
    }

    // Gradient with respect to v
    {
        Parameters p_plus = params;
        Parameters p_minus = params;
        p_plus.v += epsilon;
        p_minus.v -= epsilon;
        double l_plus = forward_propagation(x, y, p_plus).loss;
        double l_minus = forward_propagation(x, y, p_minus).loss;
        num.dv = (l_plus - l_minus) / two_eps;
    }

    // Gradient with respect to c
    {
        Parameters p_plus = params;
        Parameters p_minus = params;
        p_plus.c += epsilon;
        p_minus.c -= epsilon;
        double l_plus = forward_propagation(x, y, p_plus).loss;
        double l_minus = forward_propagation(x, y, p_minus).loss;
        num.dc = (l_plus - l_minus) / two_eps;
    }

    return num;
}

// ============================================================================
// 4. Gradient Verification
// ============================================================================
GradientCheck verify_gradients(double x, double y, const Parameters& params, double epsilon, double tolerance) {
    GradientCheck check;
    ForwardOutput fwd = forward_propagation(x, y, params);
    check.analytical = compute_analytical_gradients(x, y, params, fwd);
    check.numerical = compute_numerical_gradients(x, y, params, epsilon);

    check.abs_error.dw = std::abs(check.analytical.dw - check.numerical.dw);
    check.abs_error.db = std::abs(check.analytical.db - check.numerical.db);
    check.abs_error.dv = std::abs(check.analytical.dv - check.numerical.dv);
    check.abs_error.dc = std::abs(check.analytical.dc - check.numerical.dc);

    check.max_abs_error = std::max({
        check.abs_error.dw,
        check.abs_error.db,
        check.abs_error.dv,
        check.abs_error.dc
    });

    check.passed = (check.max_abs_error <= tolerance);
    return check;
}

// ============================================================================
// 5. Simultaneous Gradient Descent Parameter Update
//
// Rule:
//   Calculate all four gradients using the original parameter values.
//   Only after calculating all four gradients, update w, b, v and c simultaneously.
// ============================================================================
Parameters perform_simultaneous_update(const Parameters& current, const Gradients& grads, double learning_rate) {
    Parameters next;
    next.w = current.w - learning_rate * grads.dw;
    next.b = current.b - learning_rate * grads.db;
    next.v = current.v - learning_rate * grads.dv;
    next.c = current.c - learning_rate * grads.dc;
    return next;
}

// ============================================================================
// 6. Model Configuration Validation
// ============================================================================
std::string validate_config(const ModelConfig& config) {
    if (!std::isfinite(config.x)) {
        return "Input 'x' must be a finite real number.";
    }
    if (!std::isfinite(config.y)) {
        return "Target 'y' must be a finite real number.";
    }
    if (!std::isfinite(config.initial_w)) {
        return "Initial parameter 'w' must be a finite real number.";
    }
    if (!std::isfinite(config.initial_b)) {
        return "Initial parameter 'b' must be a finite real number.";
    }
    if (!std::isfinite(config.initial_v)) {
        return "Initial parameter 'v' must be a finite real number.";
    }
    if (!std::isfinite(config.initial_c)) {
        return "Initial parameter 'c' must be a finite real number.";
    }
    if (config.learning_rate <= 0.0 || !std::isfinite(config.learning_rate)) {
        return "Learning rate must be positive and finite.";
    }
    if (config.epsilon <= 0.0 || !std::isfinite(config.epsilon)) {
        return "Finite difference epsilon must be positive and finite.";
    }
    if (config.grad_tolerance <= 0.0 || !std::isfinite(config.grad_tolerance)) {
        return "Gradient tolerance must be positive and finite.";
    }
    if (config.total_updates < 1 || config.total_updates > 100000) {
        return "Total updates must be between 1 and 100000.";
    }
    return "";
}

// ============================================================================
// 7. Complete Training Routine
// ============================================================================
TrainingResult train_model(const ModelConfig& config) {
    TrainingResult result;
    result.config = config;

    // Validate parameters
    std::string val_err = validate_config(config);
    if (!val_err.empty()) {
        result.success = false;
        result.error_message = val_err;
        return result;
    }

    result.trajectory.reserve(config.total_updates + 1);

    Parameters current_params;
    current_params.w = config.initial_w;
    current_params.b = config.initial_b;
    current_params.v = config.initial_v;
    current_params.c = config.initial_c;

    double max_err_seen = 0.0;
    bool all_passed = true;

    for (int step = 0; step <= config.total_updates; ++step) {
        ForwardOutput fwd = forward_propagation(config.x, config.y, current_params);
        GradientCheck check = verify_gradients(
            config.x, config.y, current_params, config.epsilon, config.grad_tolerance
        );

        if (check.max_abs_error > max_err_seen) {
            max_err_seen = check.max_abs_error;
        }
        if (!check.passed) {
            all_passed = false;
        }

        TrajectoryEntry entry;
        entry.step = step;
        entry.params = current_params;
        entry.forward = fwd;
        entry.grad_check = check;
        result.trajectory.push_back(entry);

        // Update parameters simultaneously for the next step
        if (step < config.total_updates) {
            current_params = perform_simultaneous_update(
                current_params, check.analytical, config.learning_rate
            );
        }
    }

    result.initial_loss = result.trajectory.front().forward.loss;
    result.final_loss = result.trajectory.back().forward.loss;
    result.max_gradient_error = max_err_seen;
    result.all_grad_checks_passed = all_passed;
    result.success = true;

    return result;
}

// ============================================================================
// 8. JSON Serialization
// ============================================================================
std::string training_result_to_json(const TrainingResult& result) {
    std::ostringstream json;
    json << std::fixed << std::setprecision(8);

    if (!result.success) {
        json << "{\n"
             << "  \"status\": \"error\",\n"
             << "  \"error\": \"" << result.error_message << "\"\n"
             << "}";
        return json.str();
    }

    json << "{\n";
    json << "  \"status\": \"ok\",\n";
    json << "  \"config\": {\n";
    json << "    \"x\": " << result.config.x << ",\n";
    json << "    \"y\": " << result.config.y << ",\n";
    json << "    \"w\": " << result.config.initial_w << ",\n";
    json << "    \"b\": " << result.config.initial_b << ",\n";
    json << "    \"v\": " << result.config.initial_v << ",\n";
    json << "    \"c\": " << result.config.initial_c << ",\n";
    json << "    \"learning_rate\": " << result.config.learning_rate << ",\n";
    json << "    \"epsilon\": " << std::scientific << std::setprecision(2) << result.config.epsilon << std::fixed << std::setprecision(8) << ",\n";
    json << "    \"tolerance\": " << std::scientific << std::setprecision(2) << result.config.grad_tolerance << std::fixed << std::setprecision(8) << ",\n";
    json << "    \"grad_tolerance\": " << std::scientific << std::setprecision(2) << result.config.grad_tolerance << std::fixed << std::setprecision(8) << ",\n";
    json << "    \"total_updates\": " << result.config.total_updates << "\n";
    json << "  },\n";

    json << "  \"initial_parameters\": {\n";
    json << "    \"w\": " << result.config.initial_w << ",\n";
    json << "    \"b\": " << result.config.initial_b << ",\n";
    json << "    \"v\": " << result.config.initial_v << ",\n";
    json << "    \"c\": " << result.config.initial_c << "\n";
    json << "  },\n";

    if (!result.trajectory.empty()) {
        const auto& init_entry = result.trajectory.front();
        json << "  \"initial_gradients\": {\n";
        json << "    \"analytical\": {\n";
        json << "      \"dw\": " << init_entry.grad_check.analytical.dw << ",\n";
        json << "      \"db\": " << init_entry.grad_check.analytical.db << ",\n";
        json << "      \"dv\": " << init_entry.grad_check.analytical.dv << ",\n";
        json << "      \"dc\": " << init_entry.grad_check.analytical.dc << "\n";
        json << "    },\n";
        json << "    \"numerical\": {\n";
        json << "      \"dw\": " << init_entry.grad_check.numerical.dw << ",\n";
        json << "      \"db\": " << init_entry.grad_check.numerical.db << ",\n";
        json << "      \"dv\": " << init_entry.grad_check.numerical.dv << ",\n";
        json << "      \"dc\": " << init_entry.grad_check.numerical.dc << "\n";
        json << "    },\n";
        json << "    \"max_gradient_error\": " << std::scientific << init_entry.grad_check.max_abs_error << std::fixed << std::setprecision(8) << ",\n";
        json << "    \"grad_check_passed\": " << (init_entry.grad_check.passed ? "true" : "false") << "\n";
        json << "  },\n";
    }

    json << "  \"summary\": {\n";
    json << "    \"initial_loss\": " << result.initial_loss << ",\n";
    json << "    \"final_loss\": " << result.final_loss << ",\n";
    json << "    \"loss_reduction_pct\": " << (result.initial_loss > 0.0 ? ((1.0 - result.final_loss / result.initial_loss) * 100.0) : 0.0) << ",\n";
    json << "    \"max_gradient_error\": " << std::scientific << result.max_gradient_error << std::fixed << std::setprecision(8) << ",\n";
    json << "    \"all_grad_checks_passed\": " << (result.all_grad_checks_passed ? "true" : "false") << ",\n";
    json << "    \"total_recorded_states\": " << result.trajectory.size() << "\n";
    json << "  },\n";

    json << "  \"trajectory\": [\n";
    for (size_t i = 0; i < result.trajectory.size(); ++i) {
        const auto& e = result.trajectory[i];
        json << "    {\n";
        json << "      \"step\": " << e.step << ",\n";
        json << "      \"w\": " << e.params.w << ",\n";
        json << "      \"b\": " << e.params.b << ",\n";
        json << "      \"v\": " << e.params.v << ",\n";
        json << "      \"c\": " << e.params.c << ",\n";
        json << "      \"z\": " << e.forward.z << ",\n";
        json << "      \"h\": " << e.forward.h << ",\n";
        json << "      \"y_predicted\": " << e.forward.y_predicted << ",\n";
        json << "      \"loss\": " << e.forward.loss << ",\n";
        json << "      \"analytical\": {\n";
        json << "        \"dw\": " << e.grad_check.analytical.dw << ",\n";
        json << "        \"db\": " << e.grad_check.analytical.db << ",\n";
        json << "        \"dv\": " << e.grad_check.analytical.dv << ",\n";
        json << "        \"dc\": " << e.grad_check.analytical.dc << "\n";
        json << "      },\n";
        json << "      \"numerical\": {\n";
        json << "        \"dw\": " << e.grad_check.numerical.dw << ",\n";
        json << "        \"db\": " << e.grad_check.numerical.db << ",\n";
        json << "        \"dv\": " << e.grad_check.numerical.dv << ",\n";
        json << "        \"dc\": " << e.grad_check.numerical.dc << "\n";
        json << "      },\n";
        json << "      \"max_grad_error\": " << std::scientific << e.grad_check.max_abs_error << std::fixed << std::setprecision(8) << ",\n";
        json << "      \"grad_check_passed\": " << (e.grad_check.passed ? "true" : "false") << "\n";
        json << "    }" << (i + 1 < result.trajectory.size() ? "," : "") << "\n";
    }
    json << "  ]\n";
    json << "}\n";

    return json.str();
}

namespace {

// Helper: Trim leading and trailing whitespace
std::string trim_str(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

// Helper: Parse double from string safely
bool parse_double(const std::string& str, double& out) {
    if (str.empty()) return false;
    char* endptr = nullptr;
    out = std::strtod(str.c_str(), &endptr);
    if (endptr == str.c_str() || *endptr != '\0') return false;
    return std::isfinite(out);
}

// Helper: Parse integer from string safely
bool parse_int(const std::string& str, int& out) {
    if (str.empty()) return false;
    char* endptr = nullptr;
    long v = std::strtol(str.c_str(), &endptr, 10);
    if (endptr == str.c_str() || *endptr != '\0') return false;
    out = static_cast<int>(v);
    return true;
}

} // anonymous namespace

// ============================================================================
// 9. JSON Request Parser
// ============================================================================
bool parse_config_json(const std::string& json_str, ModelConfig& out_config, std::string& out_error) {
    ModelConfig cfg; // Starts with assignment defaults

    std::string s = trim_str(json_str);
    if (s.empty() || s == "{}") {
        out_config = cfg;
        return true;
    }

    if (s.front() != '{' || s.back() != '}') {
        out_error = "Malformed JSON: body must be a JSON object enclosed in '{ ... }'.";
        return false;
    }

    std::string content = s.substr(1, s.size() - 2);
    size_t i = 0;

    while (i < content.size()) {
        // Skip whitespace and commas
        while (i < content.size() && (std::isspace(static_cast<unsigned char>(content[i])) || content[i] == ',')) {
            ++i;
        }
        if (i >= content.size()) break;

        // Expect quoted key name
        if (content[i] != '"') {
            out_error = "Malformed JSON: expected quoted key name at index " + std::to_string(i) + ".";
            return false;
        }
        size_t key_start = i + 1;
        size_t key_end = content.find('"', key_start);
        if (key_end == std::string::npos) {
            out_error = "Malformed JSON: unterminated quote in key.";
            return false;
        }
        std::string key = content.substr(key_start, key_end - key_start);
        i = key_end + 1;

        // Expect colon ':'
        while (i < content.size() && std::isspace(static_cast<unsigned char>(content[i]))) ++i;
        if (i >= content.size() || content[i] != ':') {
            out_error = "Malformed JSON: expected ':' after key '" + key + "'.";
            return false;
        }
        ++i; // skip ':'

        // Extract value
        while (i < content.size() && std::isspace(static_cast<unsigned char>(content[i]))) ++i;
        if (i >= content.size()) {
            out_error = "Malformed JSON: missing value for key '" + key + "'.";
            return false;
        }

        size_t val_start = i;
        if (content[i] == '"') {
            // String literal passed as value
            size_t val_end = content.find('"', i + 1);
            if (val_end == std::string::npos) {
                out_error = "Malformed JSON: unterminated string value for key '" + key + "'.";
                return false;
            }
            std::string str_val = content.substr(val_start + 1, val_end - val_start - 1);
            out_error = "Invalid value for '" + key + "': expected numerical value, got string \"" + str_val + "\".";
            return false;
        } else {
            // Numerical value up to comma or end
            while (i < content.size() && content[i] != ',' && content[i] != '}') {
                ++i;
            }
            std::string val_str = trim_str(content.substr(val_start, i - val_start));
            double val_d = 0.0;
            int val_i = 0;

            if (key == "x") {
                if (!parse_double(val_str, val_d)) {
                    out_error = "Invalid value for 'x': expected finite real number, got '" + val_str + "'.";
                    return false;
                }
                cfg.x = val_d;
            } else if (key == "y") {
                if (!parse_double(val_str, val_d)) {
                    out_error = "Invalid value for 'y': expected finite real number, got '" + val_str + "'.";
                    return false;
                }
                cfg.y = val_d;
            } else if (key == "w" || key == "initial_w") {
                if (!parse_double(val_str, val_d)) {
                    out_error = "Invalid value for 'w': expected finite real number, got '" + val_str + "'.";
                    return false;
                }
                cfg.initial_w = val_d;
            } else if (key == "b" || key == "initial_b") {
                if (!parse_double(val_str, val_d)) {
                    out_error = "Invalid value for 'b': expected finite real number, got '" + val_str + "'.";
                    return false;
                }
                cfg.initial_b = val_d;
            } else if (key == "v" || key == "initial_v") {
                if (!parse_double(val_str, val_d)) {
                    out_error = "Invalid value for 'v': expected finite real number, got '" + val_str + "'.";
                    return false;
                }
                cfg.initial_v = val_d;
            } else if (key == "c" || key == "initial_c") {
                if (!parse_double(val_str, val_d)) {
                    out_error = "Invalid value for 'c': expected finite real number, got '" + val_str + "'.";
                    return false;
                }
                cfg.initial_c = val_d;
            } else if (key == "learning_rate" || key == "lr") {
                if (!parse_double(val_str, val_d)) {
                    out_error = "Invalid value for 'learning_rate': expected finite real number, got '" + val_str + "'.";
                    return false;
                }
                cfg.learning_rate = val_d;
            } else if (key == "epsilon" || key == "eps") {
                if (!parse_double(val_str, val_d)) {
                    out_error = "Invalid value for 'epsilon': expected finite real number, got '" + val_str + "'.";
                    return false;
                }
                cfg.epsilon = val_d;
            } else if (key == "tolerance" || key == "grad_tolerance") {
                if (!parse_double(val_str, val_d)) {
                    out_error = "Invalid value for 'tolerance': expected finite real number, got '" + val_str + "'.";
                    return false;
                }
                cfg.grad_tolerance = val_d;
            } else if (key == "total_updates" || key == "steps") {
                if (!parse_int(val_str, val_i)) {
                    out_error = "Invalid value for 'total_updates': expected integer, got '" + val_str + "'.";
                    return false;
                }
                cfg.total_updates = val_i;
            }
        }
    }

    std::string val_err = validate_config(cfg);
    if (!val_err.empty()) {
        out_error = val_err;
        return false;
    }

    out_config = cfg;
    return true;
}

// ============================================================================
// 10. HTTP Route Registration
// ============================================================================
void register_scalar_backprop_routes(workbench::http::Server& server) {
    server.Post("/api/neural/scalar-backprop", [](const workbench::http::Request& req, workbench::http::Response& res) {
        std::cout << "[Backend] Handling POST /api/neural/scalar-backprop (" << req.body.size() << " bytes)" << std::endl;

        ModelConfig config;
        std::string parse_err;

        if (!parse_config_json(req.body, config, parse_err)) {
            std::cout << "[Backend] Scalar backprop config validation error: " << parse_err << std::endl;
            res.status = 400;
            std::string escaped_err;
            for (char c : parse_err) {
                if (c == '"') escaped_err += "\\\"";
                else if (c == '\\') escaped_err += "\\\\";
                else if (c == '\n') escaped_err += "\\n";
                else if (c == '\r') escaped_err += "\\r";
                else escaped_err += c;
            }
            res.set_content("{\n  \"status\": \"error\",\n  \"error\": \"" + escaped_err + "\"\n}", "application/json");
            return;
        }

        auto result = train_model(config);
        std::string json_response = training_result_to_json(result);
        if (result.success) {
            std::cout << "[Backend] Scalar backprop completed (initial_loss="
                      << result.initial_loss << ", final_loss=" << result.final_loss
                      << ", states=" << result.trajectory.size() << ")" << std::endl;
            res.status = 200;
        } else {
            std::cout << "[Backend] Scalar backprop calculation error: " << result.error_message << std::endl;
            res.status = 400;
        }
        res.set_content(json_response, "application/json");
    });
}

} // namespace scalar_backprop
} // namespace workbench
