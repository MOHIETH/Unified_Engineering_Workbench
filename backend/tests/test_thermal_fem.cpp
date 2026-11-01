// ============================================================================
// Unified Engineering Workbench - Thermal FEM Unit Tests
//
// Purpose: Validates 1D steady-state thermal FEM solver, Dirichlet boundary
//          conditions, analytical solution evaluation, midpoint interpolation,
//          error convergence (quadratic O(h^2) reduction), parameter validation,
//          and robust error handling.
// ============================================================================

#include "thermal_fem.hpp"

#include <iostream>
#include <cassert>
#include <cmath>
#include <string>

using namespace workbench::thermal_fem;

// 1. Default configuration solves successfully
void test_default_configuration_solve() {
    ThermalParameters params;
    auto res = solve_thermal_problem(params);

    assert(res.success);
    assert(res.selected_solution.element_count == 40);
    assert(res.selected_solution.node_count == 41);
    assert(res.selected_solution.nodes.size() == 41);
    assert(res.selected_solution.midpoints.size() == 40);
    assert(res.convergence_table.size() == 4);

    std::cout << "  [PASS] Test 1: Default configuration solved successfully.\n";
}

// 2. Left boundary temperature equals 100 °C
void test_left_boundary_condition() {
    ThermalParameters params;
    params.t_left = 100.0;
    params.t_right = 20.0;
    auto sol = solve_1d_fem(params, 40);

    // Left node index 0
    assert(std::abs(sol.nodes[0].x_m - 0.0) < 1.0e-12);
    assert(std::abs(sol.nodes[0].t_fem - 100.0) < 1.0e-9);

    std::cout << "  [PASS] Test 2: Left boundary temperature exactly equals 100.0 °C.\n";
}

// 3. Right boundary temperature equals 20 °C
void test_right_boundary_condition() {
    ThermalParameters params;
    params.t_left = 100.0;
    params.t_right = 20.0;
    auto sol = solve_1d_fem(params, 40);

    // Right node index N-1
    int last = sol.node_count - 1;
    assert(std::abs(sol.nodes[last].x_m - 1.0) < 1.0e-12);
    assert(std::abs(sol.nodes[last].t_fem - 20.0) < 1.0e-9);

    std::cout << "  [PASS] Test 3: Right boundary temperature exactly equals 20.0 °C.\n";
}

// 4. Nodal positions span from 0 to L uniformly
void test_nodal_positions_span() {
    ThermalParameters params;
    params.length = 2.5;
    int ne = 50;
    auto sol = solve_1d_fem(params, ne);

    assert(std::abs(sol.nodes.front().x_m - 0.0) < 1.0e-12);
    assert(std::abs(sol.nodes.back().x_m - 2.5) < 1.0e-12);
    double expected_h = 2.5 / 50.0;
    for (int i = 0; i < sol.node_count; ++i) {
        double expected_x = i * expected_h;
        assert(std::abs(sol.nodes[i].x_m - expected_x) < 1.0e-10);
    }

    std::cout << "  [PASS] Test 4: Nodal positions span uniformly from 0 to L.\n";
}

// 5. Element midpoint interpolation is correct
void test_midpoint_interpolation() {
    ThermalParameters params;
    auto sol = solve_1d_fem(params, 10);

    for (int e = 0; e < sol.element_count; ++e) {
        const auto& mid = sol.midpoints[e];
        double x_expected = 0.5 * (sol.nodes[e].x_m + sol.nodes[e + 1].x_m);
        double t_expected = 0.5 * (sol.nodes[e].t_fem + sol.nodes[e + 1].t_fem);

        assert(std::abs(mid.x_mid_m - x_expected) < 1.0e-12);
        assert(std::abs(mid.t_fem - t_expected) < 1.0e-12);
    }

    std::cout << "  [PASS] Test 5: Linear FE shape function interpolation at midpoints verified.\n";
}

// 6. Analytical solution is evaluated correctly
void test_analytical_solution_evaluation() {
    ThermalParameters params;
    // T(x) = 100 - 80*x + 500*x*(1-x)
    // T(0) = 100
    // T(1) = 20
    // T(0.5) = 100 - 40 + 500*0.25 = 60 + 125 = 185.0 °C
    assert(std::abs(evaluate_analytical(params, 0.0) - 100.0) < 1.0e-10);
    assert(std::abs(evaluate_analytical(params, 1.0) - 20.0) < 1.0e-10);
    assert(std::abs(evaluate_analytical(params, 0.5) - 185.0) < 1.0e-10);

    // T(0.25) = 100 - 20 + 500*0.25*0.75 = 80 + 93.75 = 173.75 °C
    assert(std::abs(evaluate_analytical(params, 0.25) - 173.75) < 1.0e-10);

    std::cout << "  [PASS] Test 6: Analytical solution evaluated exactly at test coordinates.\n";
}

// 7. Maximum error is finite and non-negative
void test_maximum_error_properties() {
    ThermalParameters params;
    auto res = solve_thermal_problem(params);

    double err = res.selected_solution.max_absolute_error_C;
    assert(!std::isnan(err));
    assert(!std::isinf(err));
    assert(err >= 0.0);

    for (const auto& mid : res.selected_solution.midpoints) {
        assert(mid.abs_error >= 0.0);
        assert(mid.abs_error <= err + 1.0e-12);
    }

    std::cout << "  [PASS] Test 7: Maximum absolute error is finite and non-negative.\n";
}

// 8. Error decreases quadratically for 10, 20, 40, and 80 elements
void test_quadratic_error_convergence() {
    ThermalParameters params;
    auto res = solve_thermal_problem(params);

    const auto& table = res.convergence_table;
    assert(table.size() == 4);

    // Theoretical midpoint error for this problem is q/(8*k) * h^2 = 125 * h^2
    // Ne=10: h=0.10,   err = 1.25 °C
    // Ne=20: h=0.05,   err = 0.3125 °C
    // Ne=40: h=0.025,  err = 0.078125 °C
    // Ne=80: h=0.0125, err = 0.01953125 °C
    assert(std::abs(table[0].max_error_C - 1.2500000) < 1.0e-6);
    assert(std::abs(table[1].max_error_C - 0.3125000) < 1.0e-6);
    assert(std::abs(table[2].max_error_C - 0.0781250) < 1.0e-6);
    assert(std::abs(table[3].max_error_C - 0.01953125) < 1.0e-6);

    // Verify monotonic decrease: err[0] > err[1] > err[2] > err[3]
    for (size_t i = 1; i < table.size(); ++i) {
        assert(table[i].max_error_C < table[i - 1].max_error_C);
        // Error ratio should be very close to 4.0 (order 2.0)
        double ratio = table[i - 1].max_error_C / table[i].max_error_C;
        assert(std::abs(ratio - 4.0) < 1.0e-3);
        assert(table[i].has_rate);
        assert(std::abs(table[i].convergence_rate - 2.0) < 0.05);
    }

    std::cout << "  [PASS] Test 8: Midpoint error decreases quadratically (rate ~ 2.0) across 10, 20, 40, 80 meshes.\n";
}

// 9. Invalid zero or negative length is rejected
void test_invalid_length_rejected() {
    ThermalParameters p1;
    p1.length = 0.0;
    assert(!validate_parameters(p1).empty());
    assert(!solve_thermal_problem(p1).success);

    ThermalParameters p2;
    p2.length = -1.5;
    assert(!validate_parameters(p2).empty());
    assert(!solve_thermal_problem(p2).success);

    std::cout << "  [PASS] Test 9: Non-positive rod length rejected with descriptive error.\n";
}

// 10. Invalid area or conductivity is rejected
void test_invalid_area_or_conductivity_rejected() {
    ThermalParameters p_area;
    p_area.area = 0.0;
    assert(!validate_parameters(p_area).empty());
    assert(!solve_thermal_problem(p_area).success);

    p_area.area = -1.0e-4;
    assert(!validate_parameters(p_area).empty());

    ThermalParameters p_cond;
    p_cond.conductivity = 0.0;
    assert(!validate_parameters(p_cond).empty());
    assert(!solve_thermal_problem(p_cond).success);

    p_cond.conductivity = -10.0;
    assert(!validate_parameters(p_cond).empty());

    ThermalParameters p_q;
    p_q.heat_generation = -500.0;
    assert(!validate_parameters(p_q).empty());

    std::cout << "  [PASS] Test 10: Non-positive area, conductivity, and negative generation rejected.\n";
}

// 11. Invalid element counts are rejected
void test_invalid_element_counts_rejected() {
    ThermalParameters p1;
    p1.elements = 0;
    assert(!validate_parameters(p1).empty());
    assert(!solve_thermal_problem(p1).success);

    ThermalParameters p2;
    p2.elements = -10;
    assert(!validate_parameters(p2).empty());

    ThermalParameters p3;
    p3.elements = 50000; // exceeds max 10000
    assert(!validate_parameters(p3).empty());

    std::cout << "  [PASS] Test 11: Invalid element counts (< 1 or > 10000) rejected.\n";
}

// 12. Singular or invalid systems are handled safely
void test_singular_system_safety() {
    ThermalParameters p;
    // NaN / Inf inputs
    p.length = std::numeric_limits<double>::quiet_NaN();
    assert(!validate_parameters(p).empty());
    assert(!solve_thermal_problem(p).success);

    p.length = 1.0;
    p.conductivity = std::numeric_limits<double>::infinity();
    assert(!validate_parameters(p).empty());
    assert(!solve_thermal_problem(p).success);

    std::cout << "  [PASS] Test 12: NaN, infinity, and singular parameter conditions handled safely.\n";
}

// 13. JSON parsing and serialization verification
void test_json_parsing_and_serialization() {
    ThermalParameters p;
    std::string err;

    // Default empty JSON
    assert(parse_config_json("{}", p, err));
    assert(p.length == 1.0);

    // Custom valid JSON
    std::string valid_json = "{\"length\":2.0,\"conductivity\":15.0,\"elements\":80,\"t_left\":120.0}";
    assert(parse_config_json(valid_json, p, err));
    assert(p.length == 2.0);
    assert(p.conductivity == 15.0);
    assert(p.elements == 80);
    assert(p.t_left == 120.0);

    // Malformed JSON (syntax error)
    ThermalParameters p_bad;
    std::string bad_json = "{\"length\": }";
    assert(!parse_config_json(bad_json, p_bad, err));

    // Serialization test
    auto res = solve_thermal_problem(p);
    std::string out_json = solver_result_to_json(res);
    assert(out_json.find("\"status\": \"ok\"") != std::string::npos);
    assert(out_json.find("\"element_count\": 80") != std::string::npos);
    assert(out_json.find("\"convergence\": [") != std::string::npos);

    std::cout << "  [PASS] Test 13: JSON configuration parser and response serializer verified.\n";
}

int main() {
    std::cout << "=== Running 1D Thermal FEM Solver Unit Tests ===" << std::endl;

    test_default_configuration_solve();
    test_left_boundary_condition();
    test_right_boundary_condition();
    test_nodal_positions_span();
    test_midpoint_interpolation();
    test_analytical_solution_evaluation();
    test_maximum_error_properties();
    test_quadratic_error_convergence();
    test_invalid_length_rejected();
    test_invalid_area_or_conductivity_rejected();
    test_invalid_element_counts_rejected();
    test_singular_system_safety();
    test_json_parsing_and_serialization();

    std::cout << "=== All 13 Thermal FEM Unit Tests Passed Successfully! ===" << std::endl;
    return 0;
}
