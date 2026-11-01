// ============================================================================
// Unified Engineering Workbench - ASCII STL Parser Header
// 
// Purpose: Declares data structures and validation functions for parsing ASCII STL
//          (Stereolithography) geometry files in C++17.
// ============================================================================

#ifndef WORKBENCH_STL_PARSER_HPP
#define WORKBENCH_STL_PARSER_HPP

#include <string>
#include <vector>
#include <cstddef>

namespace workbench {
namespace geometry {

// Maximum allowed STL file upload size: 20 Megabytes
constexpr size_t MAX_STL_FILE_SIZE = 20 * 1024 * 1024;

struct Vector3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Triangle {
    Vector3 normal;
    Vector3 v1;
    Vector3 v2;
    Vector3 v3;
};

struct BoundingBox {
    Vector3 min{0.0f, 0.0f, 0.0f};
    Vector3 max{0.0f, 0.0f, 0.0f};
    Vector3 size{0.0f, 0.0f, 0.0f};
    Vector3 center{0.0f, 0.0f, 0.0f};
};

struct StlModel {
    std::string name;
    std::vector<Triangle> triangles;
    BoundingBox bbox;
    size_t triangle_count = 0;
};

struct StlParseResult {
    bool success = false;
    std::string error;
    StlModel model;
};

// Parses and strictly validates ASCII STL contents.
// Rejects binary STL files, malformed syntax, NaN/Inf, incomplete facets, and empty geometry.
StlParseResult parse_ascii_stl(const std::string& stl_data);

// Serializes the validated StlModel into clean JSON format for API delivery.
std::string stl_to_json(const StlModel& model);

} // namespace geometry
} // namespace workbench

#endif // WORKBENCH_STL_PARSER_HPP
