// ============================================================================
// Unified Engineering Workbench - 1D Thermal FEM Solver Implementation
//
// Purpose: Implements 1D steady-state thermal finite element analysis using
//          linear elements, Gaussian elimination with partial pivoting,
//          analytical benchmark comparison, and convergence order verification.
// ============================================================================

#include "thermal_fem.hpp"

#include <cmath>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <stdexcept>
#include <cctype>
#include <iostream>

namespace workbench {
namespace thermal_fem {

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

// Helper: Check if double is valid and finite
bool is_finite_real(double val) {
    return !std::isnan(val) && !std::isinf(val);
}

// Helper: Parse double from a string safely
bool parse_double(const std::string& str, double& out) {
    if (str.empty()) return false;
    char* endptr = nullptr;
    out = std::strtod(str.c_str(), &endptr);
    if (endptr == str.c_str() || *endptr != '\0') return false;
    return is_finite_real(out);
}

// Helper: Parse integer from a string safely
bool parse_int(const std::string& str, int& out) {
    if (str.empty()) return false;
    char* endptr = nullptr;
    long v = std::strtol(str.c_str(), &endptr, 10);
    if (endptr == str.c_str() || *endptr != '\0') return false;
    if (v < 1 || v > 100000) return false;
    out = static_cast<int>(v);
    return true;
}

// Helper: Gaussian elimination with partial pivoting for a dense N x N system
// Returns true on success, false if matrix is singular (near-zero pivot)
bool solve_linear_system(int n, std::vector<std::vector<double>>& A, std::vector<double>& b, std::vector<double>& x) {
    x.assign(n, 0.0);
    const double EPSILON = 1.0e-15;

    // Forward elimination with partial pivoting
    for (int p = 0; p < n; ++p) {
        // Find row with largest pivot in column p
        int max_row = p;
        double max_val = std::abs(A[p][p]);
        for (int r = p + 1; r < n; ++r) {
            double v = std::abs(A[r][p]);
            if (v > max_val) {
                max_val = v;
                max_row = r;
            }
        }

        // Check for singularity
        if (max_val < EPSILON) {
            return false;
        }

        // Swap pivot row if needed
        if (max_row != p) {
            std::swap(A[p], A[max_row]);
            std::swap(b[p], b[max_row]);
        }

        // Eliminate lower rows
        for (int r = p + 1; r < n; ++r) {
            double factor = A[r][p] / A[p][p];
            b[r] -= factor * b[p];
            A[r][p] = 0.0;
            for (int c = p + 1; c < n; ++c) {
                A[r][c] -= factor * A[p][c];
            }
        }
    }

    // Back substitution
    for (int r = n - 1; r >= 0; --r) {
        double sum = b[r];
        for (int c = r + 1; c < n; ++c) {
            sum -= A[r][c] * x[c];
        }
        x[r] = sum / A[r][r];
    }

    return true;
}

} // anonymous namespace

// ============================================================================
// Parameter Validation
// ============================================================================
std::string validate_parameters(const ThermalParameters& p) {
    if (!is_finite_real(p.length) || p.length <= 0.0) {
        return "Invalid parameter: Length L must be a positive finite number (got " + std::to_string(p.length) + " m).";
    }
    if (!is_finite_real(p.area) || p.area <= 0.0) {
        return "Invalid parameter: Cross-sectional area A must be a positive finite number (got " + std::to_string(p.area) + " m^2).";
    }
    if (!is_finite_real(p.conductivity) || p.conductivity <= 0.0) {
        return "Invalid parameter: Thermal conductivity k must be a positive finite number (got " + std::to_string(p.conductivity) + " W/(m K)).";
    }
    if (!is_finite_real(p.heat_generation) || p.heat_generation < 0.0) {
        return "Invalid parameter: Volumetric heat generation q must be non-negative (got " + std::to_string(p.heat_generation) + " W/m^3).";
    }
    if (!is_finite_real(p.t_left)) {
        return "Invalid parameter: Left boundary temperature T(0) must be a finite number.";
    }
    if (!is_finite_real(p.t_right)) {
        return "Invalid parameter: Right boundary temperature T(L) must be a finite number.";
    }
    if (p.elements < 1 || p.elements > 10000) {
        return "Invalid parameter: Number of elements must be between 1 and 10000 (got " + std::to_string(p.elements) + ").";
    }
    return "";
}

// ============================================================================
// Exact Analytical Solution
//
// Solves:
//   -k * d^2T/dx^2 = q  ==>  T''(x) = -q/k
// Integrating twice:
//   T(x) = -(q / (2*k)) * x^2 + C1 * x + C2
// Applying BCs:
//   T(0) = T_left   ==> C2 = T_left
//   T(L) = T_right  ==> -(q/(2k))*L^2 + C1*L + T_left = T_right
//                       C1 = (T_right - T_left)/L + (q*L)/(2*k)
// Rearranging into standard form:
//   T(x) = T_left - (T_left - T_right)*(x/L) + (q/(2*k))*x*(L - x)
// ============================================================================
double evaluate_analytical(const ThermalParameters& p, double x) {
    if (p.length <= 0.0 || p.conductivity <= 0.0) return 0.0;
    double linear_part = p.t_left - (p.t_left - p.t_right) * (x / p.length);
    double generation_part = (p.heat_generation / (2.0 * p.conductivity)) * x * (p.length - x);
    return linear_part + generation_part;
}

// ============================================================================
// 1D Linear Finite Element Solver
// ============================================================================
MeshSolution solve_1d_fem(const ThermalParameters& params, int num_elements) {
    MeshSolution sol;
    sol.element_count = num_elements;
    sol.node_count = num_elements + 1;
    sol.element_length_m = params.length / static_cast<double>(num_elements);

    int n = sol.node_count;
    double h = sol.element_length_m;
    double k = params.conductivity;
    double A = params.area;
    double q = params.heat_generation;

    // 1. Generate uniform nodal coordinates
    sol.nodes.resize(n);
    for (int i = 0; i < n; ++i) {
        sol.nodes[i].index = i;
        sol.nodes[i].x_m = static_cast<double>(i) * h;
    }
    // Ensure exact right endpoint coordinate
    sol.nodes[n - 1].x_m = params.length;

    // 2. Allocate Global Stiffness Matrix (K) and Load Vector (F)
    std::vector<std::vector<double>> K(n, std::vector<double>(n, 0.0));
    std::vector<double> F(n, 0.0);

    // 3. Assemble element contributions
    // Element stiffness: K^e = (k * A / h) * [ 1, -1; -1,  1 ]
    // Element load:      F^e = (q * A * h / 2) * [ 1; 1 ]
    double k_elem = (k * A) / h;
    double f_elem = (q * A * h) * 0.5;

    for (int e = 0; e < num_elements; ++e) {
        int i = e;
        int j = e + 1;

        K[i][i] += k_elem;
        K[i][j] -= k_elem;
        K[j][i] -= k_elem;
        K[j][j] += k_elem;

        F[i] += f_elem;
        F[j] += f_elem;
    }

    // 4. Apply Dirichlet Boundary Conditions
    // T(0) = T_left   at node 0
    // T(L) = T_right  at node N-1
    // We modify interior equations (i = 1 .. n-2) to transfer known boundary values to RHS:
    for (int i = 1; i < n - 1; ++i) {
        F[i] -= K[i][0] * params.t_left;
        F[i] -= K[i][n - 1] * params.t_right;
        K[i][0] = 0.0;
        K[i][n - 1] = 0.0;
    }

    // Set row 0: T[0] = T_left
    for (int j = 0; j < n; ++j) K[0][j] = 0.0;
    K[0][0] = 1.0;
    F[0] = params.t_left;

    // Set row n-1: T[n-1] = T_right
    for (int j = 0; j < n; ++j) K[n - 1][j] = 0.0;
    K[n - 1][n - 1] = 1.0;
    F[n - 1] = params.t_right;

    // 5. Solve linear system via Gaussian elimination with partial pivoting
    std::vector<double> T;
    bool success = solve_linear_system(n, K, F, T);
    if (!success) {
        throw std::runtime_error("Linear system is singular or ill-conditioned.");
    }

    // Assign nodal temperatures
    for (int i = 0; i < n; ++i) {
        sol.nodes[i].t_fem = T[i];
    }

    // 6. Compute element midpoint temperatures, analytical comparison, and errors
    sol.midpoints.resize(num_elements);
    double max_err = 0.0;

    for (int e = 0; e < num_elements; ++e) {
        ElementMidpoint& mid = sol.midpoints[e];
        mid.element_index = e;
        mid.x_mid_m = 0.5 * (sol.nodes[e].x_m + sol.nodes[e + 1].x_m);

        // Linear FE shape function interpolation at element midpoint (s = h/2):
        // N_1(h/2) = 0.5, N_2(h/2) = 0.5 ==> T_fem = 0.5 * (T_e + T_{e+1})
        mid.t_fem = 0.5 * (sol.nodes[e].t_fem + sol.nodes[e + 1].t_fem);

        // Exact analytical temperature at midpoint
        mid.t_analytical = evaluate_analytical(params, mid.x_mid_m);

        // Absolute error
        mid.abs_error = std::abs(mid.t_fem - mid.t_analytical);
        if (mid.abs_error > max_err) {
            max_err = mid.abs_error;
        }
    }
    sol.max_absolute_error_C = max_err;

    return sol;
}

// ============================================================================
// Full Simulation Pipeline (Selected Mesh + Convergence Table)
// ============================================================================
SolverResult solve_thermal_problem(const ThermalParameters& params) {
    SolverResult result;
    result.params = params;

    std::string err = validate_parameters(params);
    if (!err.empty()) {
        result.success = false;
        result.error_message = err;
        return result;
    }

    try {
        // 1. Solve the selected mesh requested by user
        result.selected_solution = solve_1d_fem(params, params.elements);

        // 2. Solve the standard convergence meshes: 10, 20, 40, 80 elements
        const std::vector<int> convergence_mesh_sizes = {10, 20, 40, 80};
        result.convergence_table.resize(convergence_mesh_sizes.size());

        for (size_t i = 0; i < convergence_mesh_sizes.size(); ++i) {
            int ne = convergence_mesh_sizes[i];
            MeshSolution mesh_sol = solve_1d_fem(params, ne);

            ConvergenceEntry& entry = result.convergence_table[i];
            entry.elements = ne;
            entry.nodes = ne + 1;
            entry.h_m = params.length / static_cast<double>(ne);
            entry.max_error_C = mesh_sol.max_absolute_error_C;

            // Calculate empirical convergence order: rate = ln(E_{k-1}/E_k) / ln(h_{k-1}/h_k)
            if (i > 0) {
                double e_prev = result.convergence_table[i - 1].max_error_C;
                double h_prev = result.convergence_table[i - 1].h_m;
                double e_curr = entry.max_error_C;
                double h_curr = entry.h_m;

                if (e_prev > 1.0e-14 && e_curr > 1.0e-14 && h_prev > h_curr) {
                    entry.convergence_rate = std::log(e_prev / e_curr) / std::log(h_prev / h_curr);
                    entry.has_rate = true;
                } else {
                    entry.convergence_rate = 0.0;
                    entry.has_rate = false;
                }
            } else {
                entry.convergence_rate = 0.0;
                entry.has_rate = false;
            }
        }

        result.success = true;
    } catch (const std::exception& ex) {
        result.success = false;
        result.error_message = "Solver error: " + std::string(ex.what());
    }

    return result;
}

// ============================================================================
// Simple, Safe JSON Parser for Problem Configuration
// ============================================================================
bool parse_config_json(const std::string& json_str, ThermalParameters& out_params, std::string& out_error) {
    // Default parameters
    out_params = ThermalParameters();

    std::string s = trim_str(json_str);
    if (s.empty() || s == "{}") {
        return true; // use defaults
    }

    if (s.front() != '{' || s.back() != '}') {
        out_error = "Malformed JSON: body must be a JSON object enclosed in '{ ... }'.";
        return false;
    }

    // Strip outer braces
    std::string content = s.substr(1, s.size() - 2);

    // Tokenize key-value pairs separated by commas
    size_t i = 0;
    while (i < content.size()) {
        // Skip whitespace
        while (i < content.size() && (std::isspace(static_cast<unsigned char>(content[i])) || content[i] == ',')) {
            ++i;
        }
        if (i >= content.size()) break;

        // Expect key enclosed in quotes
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
        while (i < content.size() && content[i] != ',' && content[i] != '}') {
            ++i;
        }
        std::string val_str = trim_str(content.substr(val_start, i - val_start));

        // Assign parameters
        double val_d = 0.0;
        int val_i = 0;

        if (key == "length") {
            if (!parse_double(val_str, val_d)) {
                out_error = "Invalid value for 'length': expected finite real number, got '" + val_str + "'.";
                return false;
            }
            out_params.length = val_d;
        } else if (key == "area") {
            if (!parse_double(val_str, val_d)) {
                out_error = "Invalid value for 'area': expected finite real number, got '" + val_str + "'.";
                return false;
            }
            out_params.area = val_d;
        } else if (key == "conductivity") {
            if (!parse_double(val_str, val_d)) {
                out_error = "Invalid value for 'conductivity': expected finite real number, got '" + val_str + "'.";
                return false;
            }
            out_params.conductivity = val_d;
        } else if (key == "heat_generation") {
            if (!parse_double(val_str, val_d)) {
                out_error = "Invalid value for 'heat_generation': expected finite real number, got '" + val_str + "'.";
                return false;
            }
            out_params.heat_generation = val_d;
        } else if (key == "t_left") {
            if (!parse_double(val_str, val_d)) {
                out_error = "Invalid value for 't_left': expected finite real number, got '" + val_str + "'.";
                return false;
            }
            out_params.t_left = val_d;
        } else if (key == "t_right") {
            if (!parse_double(val_str, val_d)) {
                out_error = "Invalid value for 't_right': expected finite real number, got '" + val_str + "'.";
                return false;
            }
            out_params.t_right = val_d;
        } else if (key == "elements") {
            if (!parse_int(val_str, val_i)) {
                out_error = "Invalid value for 'elements': expected positive integer, got '" + val_str + "'.";
                return false;
            }
            out_params.elements = val_i;
        } else {
            // Ignore unknown keys gracefully or return error
            // Allow flexibility while parsing
        }
    }

    return true;
}

// ============================================================================
// Serialize Result to JSON String
// ============================================================================
std::string solver_result_to_json(const SolverResult& res) {
    if (!res.success) {
        std::ostringstream err_json;
        err_json << "{\n";
        err_json << "  \"status\": \"error\",\n";
        err_json << "  \"error\": \"";
        for (char c : res.error_message) {
            if (c == '"') err_json << "\\\"";
            else if (c == '\\') err_json << "\\\\";
            else if (c == '\n') err_json << "\\n";
            else if (c == '\r') err_json << "\\r";
            else err_json << c;
        }
        err_json << "\"\n";
        err_json << "}\n";
        return err_json.str();
    }

    std::ostringstream json;
    json << std::fixed << std::setprecision(8);

    json << "{\n";
    json << "  \"status\": \"ok\",\n";
    json << "  \"service\": \"1D Thermal FEM Steady-State Solver\",\n";

    // Parameters block
    json << "  \"parameters\": {\n";
    json << "    \"length\": " << res.params.length << ",\n";
    json << "    \"area\": " << res.params.area << ",\n";
    json << "    \"conductivity\": " << res.params.conductivity << ",\n";
    json << "    \"heat_generation\": " << res.params.heat_generation << ",\n";
    json << "    \"t_left\": " << res.params.t_left << ",\n";
    json << "    \"t_right\": " << res.params.t_right << ",\n";
    json << "    \"elements\": " << res.params.elements << ",\n";
    json << "    \"units\": {\n";
    json << "      \"length\": \"m\",\n";
    json << "      \"area\": \"m^2\",\n";
    json << "      \"conductivity\": \"W/(m K)\",\n";
    json << "      \"heat_generation\": \"W/m^3\",\n";
    json << "      \"temperature\": \"°C\"\n";
    json << "    }\n";
    json << "  },\n";

    // Selected Mesh Solution
    const auto& sol = res.selected_solution;
    json << "  \"selected_mesh\": {\n";
    json << "    \"element_count\": " << sol.element_count << ",\n";
    json << "    \"node_count\": " << sol.node_count << ",\n";
    json << "    \"element_length_m\": " << sol.element_length_m << ",\n";
    json << "    \"max_absolute_error_C\": " << sol.max_absolute_error_C << ",\n";

    // Nodes array
    json << "    \"nodes\": [\n";
    for (size_t i = 0; i < sol.nodes.size(); ++i) {
        json << "      {\"index\":" << sol.nodes[i].index
             << ",\"x_m\":" << sol.nodes[i].x_m
             << ",\"t_fem_C\":" << sol.nodes[i].t_fem << "}";
        if (i + 1 < sol.nodes.size()) json << ",";
        json << "\n";
    }
    json << "    ],\n";

    // Midpoints array
    json << "    \"midpoints\": [\n";
    for (size_t i = 0; i < sol.midpoints.size(); ++i) {
        const auto& m = sol.midpoints[i];
        json << "      {\"element_index\":" << m.element_index
             << ",\"x_m\":" << m.x_mid_m
             << ",\"t_fem_C\":" << m.t_fem
             << ",\"t_analytical_C\":" << m.t_analytical
             << ",\"absolute_error_C\":" << m.abs_error << "}";
        if (i + 1 < sol.midpoints.size()) json << ",";
        json << "\n";
    }
    json << "    ]\n";
    json << "  },\n";

    // Convergence study table
    json << "  \"convergence\": [\n";
    for (size_t i = 0; i < res.convergence_table.size(); ++i) {
        const auto& c = res.convergence_table[i];
        json << "    {\"elements\":" << c.elements
             << ",\"nodes\":" << c.nodes
             << ",\"h_m\":" << c.h_m
             << ",\"max_error_C\":" << c.max_error_C
             << ",\"convergence_rate\":";
        if (c.has_rate) {
            json << c.convergence_rate;
        } else {
            json << "null";
        }
        json << "}";
        if (i + 1 < res.convergence_table.size()) json << ",";
        json << "\n";
    }
    json << "  ]\n";
    json << "}\n";

    return json.str();
}

} // namespace thermal_fem
} // namespace workbench
