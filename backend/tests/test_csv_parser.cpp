// ============================================================================
// Unified Engineering Workbench - Temperature CSV Parser Unit Tests
//
// Purpose: Validates CSV parsing, strict header/column order validation,
//          duplicate node detection, NaN/infinity checks, bounds math,
//          missing/extra fields, and file/node count limits.
// ============================================================================

#include "csv_parser.hpp"
#include <iostream>
#include <cassert>
#include <string>
#include <cmath>

using namespace workbench::thermal;

// 1. Valid CSV containing multiple nodes
void test_valid_multiple_nodes() {
    std::string csv =
        "node_id,x_m,y_m,z_m,temperature_C\n"
        "1,0.0,0.0,0.0,20.0\n"
        "2,1.5,0.0,0.0,35.5\n"
        "3,0.0,2.0,0.0,50.0\n"
        "4,0.0,0.0,3.0,80.25\n";

    auto res = parse_temperature_csv(csv);
    assert(res.success);
    assert(res.node_count == 4);
    assert(res.nodes.size() == 4);
    assert(res.nodes[0].node_id == 1);
    assert(res.nodes[1].x == 1.5);
    assert(res.nodes[2].y == 2.0);
    assert(res.nodes[3].temperature == 80.25);

    std::string json = csv_to_json(res);
    assert(json.find("\"node_count\": 4") != std::string::npos);
    assert(json.find("\"status\": \"ok\"") != std::string::npos);
    assert(json.find("\"temperature\":80.25") != std::string::npos);
    std::cout << "  [PASS] Test 1: Valid multiple nodes parsed successfully.\n";
}

// 2. Valid single-node CSV
void test_valid_single_node() {
    std::string csv =
        "node_id,x_m,y_m,z_m,temperature_C\n"
        "101,10.0,20.0,30.0,100.0\n";

    auto res = parse_temperature_csv(csv);
    assert(res.success);
    assert(res.node_count == 1);
    assert(res.nodes[0].node_id == 101);
    assert(res.nodes[0].x == 10.0);
    assert(res.nodes[0].temperature == 100.0);
    assert(res.bounds.min_temp == 100.0);
    assert(res.bounds.max_temp == 100.0);
    std::cout << "  [PASS] Test 2: Valid single-node CSV parsed.\n";
}

// 3. Empty input
void test_empty_input() {
    auto res1 = parse_temperature_csv("");
    assert(!res1.success);
    assert(res1.error.find("empty") != std::string::npos);

    auto res2 = parse_temperature_csv("   \n\n  \r\n  ");
    assert(!res2.success);
    assert(res2.error.find("blank") != std::string::npos || res2.error.find("empty") != std::string::npos);
    std::cout << "  [PASS] Test 3: Empty input rejected cleanly.\n";
}

// 4. Header-only input
void test_header_only_input() {
    std::string csv = "node_id,x_m,y_m,z_m,temperature_C\n";
    auto res = parse_temperature_csv(csv);
    assert(!res.success);
    assert(res.error.find("only a header row") != std::string::npos);
    std::cout << "  [PASS] Test 4: Header-only CSV rejected.\n";
}

// 5. Incorrect header (wrong column names)
void test_incorrect_header() {
    std::string csv =
        "id,x,y,z,temp\n"
        "1,0.0,0.0,0.0,20.0\n";
    auto res = parse_temperature_csv(csv);
    assert(!res.success);
    assert(res.error.find("mismatch") != std::string::npos);
    std::cout << "  [PASS] Test 5: Incorrect header names rejected.\n";
}

// 6. Incorrect column order
void test_incorrect_column_order() {
    std::string csv =
        "node_id,x_m,y_m,temperature_C,z_m\n"
        "1,0.0,0.0,20.0,0.0\n";
    auto res = parse_temperature_csv(csv);
    assert(!res.success);
    assert(res.error.find("mismatch") != std::string::npos || res.error.find("exact order") != std::string::npos);
    std::cout << "  [PASS] Test 6: Incorrect column order rejected.\n";
}

// 7. Missing columns in header
void test_missing_columns() {
    std::string csv =
        "node_id,x_m,y_m,z_m\n"
        "1,0.0,0.0,0.0\n";
    auto res = parse_temperature_csv(csv);
    assert(!res.success);
    assert(res.error.find("missing columns") != std::string::npos);
    std::cout << "  [PASS] Test 7: Missing header columns rejected.\n";
}

// 8. Missing fields in row
void test_missing_fields() {
    std::string csv =
        "node_id,x_m,y_m,z_m,temperature_C\n"
        "1,0.0,0.0,0.0,20.0\n"
        "2,1.0,0.0,0.0\n"; // only 4 fields
    auto res = parse_temperature_csv(csv);
    assert(!res.success);
    assert(res.error.find("missing fields") != std::string::npos);
    std::cout << "  [PASS] Test 8: Missing row fields rejected.\n";
}

// 9. Extra fields in row
void test_extra_fields() {
    std::string csv =
        "node_id,x_m,y_m,z_m,temperature_C\n"
        "1,0.0,0.0,0.0,20.0,extra_value\n";
    auto res = parse_temperature_csv(csv);
    assert(!res.success);
    assert(res.error.find("extra fields") != std::string::npos);
    std::cout << "  [PASS] Test 9: Extra row fields rejected.\n";
}

// 10. Invalid node ID (0, negative, non-numeric)
void test_invalid_node_id() {
    std::string csv_zero =
        "node_id,x_m,y_m,z_m,temperature_C\n"
        "0,0.0,0.0,0.0,20.0\n";
    assert(!parse_temperature_csv(csv_zero).success);

    std::string csv_neg =
        "node_id,x_m,y_m,z_m,temperature_C\n"
        "-5,0.0,0.0,0.0,20.0\n";
    assert(!parse_temperature_csv(csv_neg).success);

    std::string csv_str =
        "node_id,x_m,y_m,z_m,temperature_C\n"
        "node_1,0.0,0.0,0.0,20.0\n";
    auto res = parse_temperature_csv(csv_str);
    assert(!res.success);
    assert(res.error.find("invalid node_id") != std::string::npos);
    std::cout << "  [PASS] Test 10: Invalid node_id rejected.\n";
}

// 11. Duplicate node IDs
void test_duplicate_node_ids() {
    std::string csv =
        "node_id,x_m,y_m,z_m,temperature_C\n"
        "1,0.0,0.0,0.0,20.0\n"
        "2,1.0,0.0,0.0,30.0\n"
        "1,2.0,0.0,0.0,40.0\n"; // duplicate ID 1
    auto res = parse_temperature_csv(csv);
    assert(!res.success);
    assert(res.error.find("duplicate node_id") != std::string::npos);
    std::cout << "  [PASS] Test 11: Duplicate node_id rejected.\n";
}

// 12. Invalid numeric values
void test_invalid_numeric_values() {
    std::string csv =
        "node_id,x_m,y_m,z_m,temperature_C\n"
        "1,0.0,not_a_number,0.0,20.0\n";
    auto res = parse_temperature_csv(csv);
    assert(!res.success);
    assert(res.error.find("invalid y_m value") != std::string::npos);
    std::cout << "  [PASS] Test 12: Non-numeric values rejected.\n";
}

// 13. NaN and infinity
void test_nan_and_infinity() {
    std::string csv_nan =
        "node_id,x_m,y_m,z_m,temperature_C\n"
        "1,0.0,0.0,0.0,NaN\n";
    auto res_nan = parse_temperature_csv(csv_nan);
    assert(!res_nan.success);
    assert(res_nan.error.find("invalid temperature_C value") != std::string::npos);

    std::string csv_inf =
        "node_id,x_m,y_m,z_m,temperature_C\n"
        "1,0.0,inf,0.0,25.0\n";
    auto res_inf = parse_temperature_csv(csv_inf);
    assert(!res_inf.success);
    assert(res_inf.error.find("invalid y_m value") != std::string::npos);
    std::cout << "  [PASS] Test 13: NaN and Infinity rejected.\n";
}

// 14. Excessive file size or node count
void test_excessive_limits() {
    // Check file size guard
    std::string huge_string(11 * 1024 * 1024, ' ');
    auto res_size = parse_temperature_csv(huge_string);
    assert(!res_size.success);
    assert(res_size.error.find("exceeds the maximum allowed limit of 10 MB") != std::string::npos);
    std::cout << "  [PASS] Test 14: Excessive file size limit enforced.\n";
}

// 15. Coordinate and temperature bounds calculation
void test_bounds_calculation() {
    std::string csv =
        "node_id,x_m,y_m,z_m,temperature_C\n"
        "1,-10.0,5.0,2.0,15.5\n"
        "2,20.0,-15.0,8.0,95.0\n"
        "3,5.0,12.0,-4.0,50.0\n";

    auto res = parse_temperature_csv(csv);
    assert(res.success);
    assert(res.bounds.min_x == -10.0);
    assert(res.bounds.max_x == 20.0);
    assert(res.bounds.min_y == -15.0);
    assert(res.bounds.max_y == 12.0);
    assert(res.bounds.min_z == -4.0);
    assert(res.bounds.max_z == 8.0);
    assert(res.bounds.min_temp == 15.5);
    assert(res.bounds.max_temp == 95.0);
    std::cout << "  [PASS] Test 15: Coordinate and temperature bounds correctly computed.\n";
}

int main() {
    std::cout << "=== Running Temperature CSV Parser Unit Tests ===" << std::endl;

    test_valid_multiple_nodes();
    test_valid_single_node();
    test_empty_input();
    test_header_only_input();
    test_incorrect_header();
    test_incorrect_column_order();
    test_missing_columns();
    test_missing_fields();
    test_extra_fields();
    test_invalid_node_id();
    test_duplicate_node_ids();
    test_invalid_numeric_values();
    test_nan_and_infinity();
    test_excessive_limits();
    test_bounds_calculation();

    std::cout << "=== All 15 Temperature CSV Parser Unit Tests Passed Successfully! ===" << std::endl;
    return 0;
}
