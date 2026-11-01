// ============================================================================
// Unified Engineering Workbench - 1D Thermal FEM Solver Header
//
// Purpose: Declares data structures and algorithms for 1D steady-state thermal
//          finite element analysis of a uniform rod with volumetric heat generation.
//
// Governing Equation:
//   -d/dx (k * A * dT/dx) = q * A
//
// For constant k and A:
//   -k * d^2T/dx^2 = q  ==>  d^2T/dx^2 = -q / k
//
// Boundary Conditions:
//   T(0) = T_left   (Dirichlet)
//   T(L) = T_right  (Dirichlet)
//
// Analytical Solution:
//   T(x) = T_left - (T_left - T_right) * (x / L) + [q / (2 * k)] * x * (L - x)
//
// Standard Problem Specification (PASS Science Works Task C):
//   L       = 1.0 m
//   A       = 1.0e-4 m^2
//   k       = 10.0 W/(m K)
//   q       = 10000.0 W/m^3
//   T_left  = 100.0 °C
//   T_right = 20.0 °C
// ============================================================================

#ifndef WORKBENCH_THERMAL_FEM_HPP
#define WORKBENCH_THERMAL_FEM_HPP

#include <string>
#include <vector>
#include <cstddef>

namespace workbench {
namespace thermal_fem {

// Problem input parameters
struct ThermalParameters {
    double length          = 1.0;       // Rod length L [m]
    double area            = 1.0e-4;    // Cross-sectional area A [m^2]
    double conductivity    = 10.0;      // Thermal conductivity k [W/(m K)]
    double heat_generation = 10000.0;   // Volumetric heat generation q [W/m^3]
    double t_left          = 100.0;     // Left boundary temperature T(0) [°C]
    double t_right         = 20.0;      // Right boundary temperature T(L) [°C]
    int    elements        = 40;        // Number of elements for selected mesh
};

// Single node in the 1D FE mesh
struct FemNode {
    int    index = 0;       // Node index (0 .. N-1)
    double x_m   = 0.0;     // Position along the rod [m]
    double t_fem = 0.0;     // Computed temperature [°C]
};

// Element midpoint comparison between FEM interpolation and analytical solution
struct ElementMidpoint {
    int    element_index = 0;       // Element index (0 .. Ne-1)
    double x_mid_m       = 0.0;     // Midpoint position [m]
    double t_fem         = 0.0;     // Linear FE interpolated temperature [°C]
    double t_analytical  = 0.0;     // Exact analytical temperature [°C]
    double abs_error     = 0.0;     // Absolute error |T_fem - T_analytical| [°C]
};

// Solution for a single mesh resolution
struct MeshSolution {
    int                          element_count        = 0;
    int                          node_count           = 0;
    double                       element_length_m     = 0.0;
    double                       max_absolute_error_C = 0.0;
    std::vector<FemNode>         nodes;
    std::vector<ElementMidpoint> midpoints;
};

// Entry in the mesh convergence study (e.g. 10, 20, 40, 80 elements)
struct ConvergenceEntry {
    int    elements         = 0;
    int    nodes            = 0;
    double h_m              = 0.0;     // Element length h [m]
    double max_error_C      = 0.0;     // Maximum absolute midpoint error [°C]
    double convergence_rate = 0.0;     // Empirical order of accuracy (log2 error ratio)
    bool   has_rate         = false;   // True if convergence rate is computed against previous mesh
};

// Complete solver response containing the selected mesh and convergence study
struct SolverResult {
    bool                          success = false;
    std::string                   error_message;
    ThermalParameters             params;
    MeshSolution                  selected_solution;
    std::vector<ConvergenceEntry> convergence_table;
};

// Validates physical parameters; returns empty string if valid, error message otherwise
std::string validate_parameters(const ThermalParameters& params);

// Evaluates the exact analytical temperature T(x)
double evaluate_analytical(const ThermalParameters& params, double x);

// Solves 1D steady-state thermal FE problem for a specified number of elements
MeshSolution solve_1d_fem(const ThermalParameters& params, int num_elements);

// Executes the complete simulation: solves the requested mesh and computes convergence table
SolverResult solve_thermal_problem(const ThermalParameters& params);

// Parses JSON input request string into ThermalParameters
bool parse_config_json(const std::string& json_str, ThermalParameters& out_params, std::string& out_error);

// Serializes SolverResult into formatted JSON string for REST API response
std::string solver_result_to_json(const SolverResult& result);

} // namespace thermal_fem
} // namespace workbench

#endif // WORKBENCH_THERMAL_FEM_HPP
