// ============================================================================
// Unified Engineering Workbench - STL Parser Unit Tests
// 
// Purpose: Validates ASCII STL parsing, error handling, binary detection,
//          incomplete triangles, NaN/infinity checks, and bounding box math.
// ============================================================================

#include "stl_parser.hpp"
#include <iostream>
#include <cassert>
#include <string>
#include <cstdint>
#include <cstring>

using namespace workbench::geometry;

void test_valid_single_triangle() {
    std::string stl =
        "solid single_triangle\n"
        "  facet normal 0.0 0.0 1.0\n"
        "    outer loop\n"
        "      vertex 0.0 0.0 0.0\n"
        "      vertex 2.0 0.0 0.0\n"
        "      vertex 0.0 3.0 0.0\n"
        "    endloop\n"
        "  endfacet\n"
        "endsolid single_triangle\n";

    auto res = parse_ascii_stl(stl);
    assert(res.success);
    assert(res.model.triangle_count == 1);
    assert(res.model.name == "single_triangle");
    assert(res.model.bbox.min.x == 0.0f);
    assert(res.model.bbox.max.x == 2.0f);
    assert(res.model.bbox.max.y == 3.0f);
    assert(res.model.bbox.size.x == 2.0f);
    assert(res.model.bbox.size.y == 3.0f);

    std::string json = stl_to_json(res.model);
    assert(json.find("\"triangle_count\": 1") != std::string::npos);
    assert(json.find("\"status\": \"ok\"") != std::string::npos);
    std::cout << "  [PASS] Test 1: Valid single triangle parsed successfully.\n";
}

void test_valid_multiple_triangles() {
    std::string stl =
        "solid quad\n"
        "  facet normal 0.0 0.0 1.0\n"
        "    outer loop\n"
        "      vertex 0.0 0.0 0.0\n"
        "      vertex 1.0 0.0 0.0\n"
        "      vertex 1.0 1.0 0.0\n"
        "    endloop\n"
        "  endfacet\n"
        "  facet normal 0.0 0.0 1.0\n"
        "    outer loop\n"
        "      vertex 0.0 0.0 0.0\n"
        "      vertex 1.0 1.0 0.0\n"
        "      vertex 0.0 1.0 0.0\n"
        "    endloop\n"
        "  endfacet\n"
        "endsolid quad\n";

    auto res = parse_ascii_stl(stl);
    assert(res.success);
    assert(res.model.triangle_count == 2);
    assert(res.model.bbox.min.x == 0.0f && res.model.bbox.max.x == 1.0f);
    assert(res.model.bbox.min.y == 0.0f && res.model.bbox.max.y == 1.0f);

    std::string json = stl_to_json(res.model);
    assert(json.find("\"triangle_count\": 2") != std::string::npos);
    std::cout << "  [PASS] Test 2: Valid multi-triangle mesh parsed successfully.\n";
}

void test_empty_input() {
    auto res1 = parse_ascii_stl("");
    assert(!res1.success);
    assert(res1.error.find("empty") != std::string::npos);

    auto res2 = parse_ascii_stl("   \n\t  \r\n  ");
    assert(!res2.success);
    assert(res2.error.find("empty") != std::string::npos);
    std::cout << "  [PASS] Test 3: Empty input rejected with clear error.\n";
}

void test_malformed_stl() {
    // Missing 'solid' header
    std::string stl_no_solid =
        "facet normal 0.0 0.0 1.0\n"
        "  outer loop\n"
        "    vertex 0.0 0.0 0.0\n"
        "    vertex 1.0 0.0 0.0\n"
        "    vertex 0.0 1.0 0.0\n"
        "  endloop\n"
        "endfacet\n"
        "endsolid\n";

    auto res1 = parse_ascii_stl(stl_no_solid);
    assert(!res1.success);
    assert(res1.error.find("solid") != std::string::npos);

    // Missing endsolid
    std::string stl_no_endsolid =
        "solid broken\n"
        "  facet normal 0.0 0.0 1.0\n"
        "    outer loop\n"
        "      vertex 0.0 0.0 0.0\n"
        "      vertex 1.0 0.0 0.0\n"
        "      vertex 0.0 1.0 0.0\n"
        "    endloop\n"
        "  endfacet\n";

    auto res2 = parse_ascii_stl(stl_no_endsolid);
    assert(!res2.success);
    assert(res2.error.find("endsolid") != std::string::npos);

    // Unexpected tokens inside facet
    std::string stl_bad_tokens =
        "solid broken\n"
        "  facet normal 0.0 0.0 1.0\n"
        "    unexpected_keyword\n"
        "endsolid broken\n";

    auto res3 = parse_ascii_stl(stl_bad_tokens);
    assert(!res3.success);
    assert(res3.error.find("expected 'outer'") != std::string::npos);
    std::cout << "  [PASS] Test 4: Malformed STL syntax rejected with line-numbered errors.\n";
}

void test_incomplete_triangle() {
    // Only 2 vertices provided before endloop
    std::string stl_two_vertices =
        "solid incomplete\n"
        "  facet normal 0.0 0.0 1.0\n"
        "    outer loop\n"
        "      vertex 0.0 0.0 0.0\n"
        "      vertex 1.0 0.0 0.0\n"
        "    endloop\n"
        "  endfacet\n"
        "endsolid incomplete\n";

    auto res = parse_ascii_stl(stl_two_vertices);
    assert(!res.success);
    assert(res.error.find("Incomplete triangle") != std::string::npos);
    std::cout << "  [PASS] Test 5: Incomplete triangle rejected.\n";
}

void test_nan_or_infinity() {
    // NaN coordinate
    std::string stl_nan =
        "solid nan_test\n"
        "  facet normal 0.0 0.0 1.0\n"
        "    outer loop\n"
        "      vertex 0.0 NaN 0.0\n"
        "      vertex 1.0 0.0 0.0\n"
        "      vertex 0.0 1.0 0.0\n"
        "    endloop\n"
        "  endfacet\n"
        "endsolid nan_test\n";

    auto res1 = parse_ascii_stl(stl_nan);
    assert(!res1.success);
    assert(res1.error.find("Invalid numeric value") != std::string::npos);

    // Infinity coordinate
    std::string stl_inf =
        "solid inf_test\n"
        "  facet normal 0.0 0.0 1.0\n"
        "    outer loop\n"
        "      vertex 0.0 0.0 0.0\n"
        "      vertex inf 0.0 0.0\n"
        "      vertex 0.0 1.0 0.0\n"
        "    endloop\n"
        "  endfacet\n"
        "endsolid inf_test\n";

    auto res2 = parse_ascii_stl(stl_inf);
    assert(!res2.success);
    assert(res2.error.find("Invalid numeric value") != std::string::npos);
    std::cout << "  [PASS] Test 6: NaN and infinity values rejected.\n";
}

void test_no_triangles() {
    std::string stl_empty_solid =
        "solid empty_mesh\n"
        "endsolid empty_mesh\n";

    auto res = parse_ascii_stl(stl_empty_solid);
    assert(!res.success);
    assert(res.error.find("contains no triangles") != std::string::npos);
    std::cout << "  [PASS] Test 7: STL with zero triangles rejected.\n";
}

void test_binary_stl_rejection() {
    // 80 bytes header + 4 bytes count (1 triangle) + 50 bytes triangle data
    std::string binary_data(84 + 50, '\0');
    // Header can say anything
    std::memcpy(&binary_data[0], "solid binary_model_simulated", 28);
    uint32_t count = 1;
    std::memcpy(&binary_data[80], &count, 4);

    auto res1 = parse_ascii_stl(binary_data);
    assert(!res1.success);
    assert(res1.error.find("Binary STL") != std::string::npos);

    // Short binary containing null bytes
    std::string null_byte_stl = std::string("solid bad\0facet normal 0 0 1", 28);
    auto res2 = parse_ascii_stl(null_byte_stl);
    assert(!res2.success);
    assert(res2.error.find("Binary STL") != std::string::npos);
    std::cout << "  [PASS] Test 8: Unsupported binary STL detected and rejected.\n";
}

int main() {
    std::cout << "====================================================\n";
    std::cout << "       Running ASCII STL Parser Unit Tests          \n";
    std::cout << "====================================================\n";

    test_valid_single_triangle();
    test_valid_multiple_triangles();
    test_empty_input();
    test_malformed_stl();
    test_incomplete_triangle();
    test_nan_or_infinity();
    test_no_triangles();
    test_binary_stl_rejection();

    std::cout << "====================================================\n";
    std::cout << "  All STL Parser Unit Tests Passed Successfully!    \n";
    std::cout << "====================================================\n";
    return 0;
}
