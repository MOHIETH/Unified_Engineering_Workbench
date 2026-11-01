// ============================================================================
// Unified Engineering Workbench - ASCII STL Parser Implementation
// 
// Purpose: Implements strict parsing and validation for ASCII STL 3D geometry files.
//          Rejects binary files, malformed syntax, NaN/Inf, and empty models.
// ============================================================================

#include "stl_parser.hpp"
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <limits>
#include <iomanip>

namespace workbench {
namespace geometry {

namespace {

// Helper: Convert string to lowercase
std::string to_lower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

// Helper: Safely parse a float and check for NaN / Infinity
bool parse_finite_float(const std::string& token, float& out_val) {
    if (token.empty()) return false;
    char* endptr = nullptr;
    out_val = std::strtof(token.c_str(), &endptr);
    if (endptr == token.c_str() || *endptr != '\0') {
        return false;
    }
    if (std::isnan(out_val) || std::isinf(out_val)) {
        return false;
    }
    return true;
}

// Token structure tracking line numbers for readable error reporting
struct Token {
    std::string text;
    size_t line = 1;
};

// Simple tokenizer that tracks line numbers
std::vector<Token> tokenize(const std::string& data, std::string& error_out) {
    std::vector<Token> tokens;
    tokens.reserve(data.size() / 16);

    size_t line = 1;
    size_t i = 0;
    const size_t len = data.size();

    while (i < len) {
        char c = data[i];

        // Track newlines
        if (c == '\n') {
            ++line;
            ++i;
            continue;
        }

        // Skip whitespace
        if (std::isspace(static_cast<unsigned char>(c))) {
            ++i;
            continue;
        }

        // Read token
        size_t start = i;
        while (i < len && !std::isspace(static_cast<unsigned char>(data[i]))) {
            ++i;
        }

        tokens.push_back({data.substr(start, i - start), line});
    }

    if (tokens.empty()) {
        error_out = "STL file contains no tokens (empty file).";
    }

    return tokens;
}

// Detect if data represents binary STL
bool is_binary_stl(const std::string& data, std::string& reason) {
    if (data.size() < 6) return false;

    // Check for null bytes or control characters in the file
    size_t check_len = std::min(data.size(), static_cast<size_t>(4096));
    for (size_t i = 0; i < check_len; ++i) {
        unsigned char c = static_cast<unsigned char>(data[i]);
        if (c == '\0') {
            reason = "Binary STL format detected (contains null bytes). Only ASCII STL files are supported.";
            return true;
        }
        if (c < 9 || (c >= 14 && c <= 31)) {
            reason = "Binary or non-ASCII control characters detected. Only ASCII STL files are supported.";
            return true;
        }
    }

    // Binary STL has 80-byte header + 4-byte uint32 triangle count + 50 bytes per triangle
    if (data.size() >= 84) {
        uint32_t triangle_count = 0;
        std::memcpy(&triangle_count, data.data() + 80, 4);
        if (triangle_count > 0 && 84 + static_cast<size_t>(triangle_count) * 50 == data.size()) {
            reason = "Binary STL format detected (matches 80-byte header + 50-byte record structure). Only ASCII STL files are supported.";
            return true;
        }
    }

    return false;
}

// Escape string for JSON
std::string escape_json(const std::string& s) {
    std::ostringstream o;
    for (char c : s) {
        if (c == '"') o << "\\\"";
        else if (c == '\\') o << "\\\\";
        else if (c == '\b') o << "\\b";
        else if (c == '\f') o << "\\f";
        else if (c == '\n') o << "\\n";
        else if (c == '\r') o << "\\r";
        else if (c == '\t') o << "\\t";
        else if (static_cast<unsigned char>(c) <= 0x1f) {
            o << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c);
        } else {
            o << c;
        }
    }
    return o.str();
}

} // anonymous namespace

StlParseResult parse_ascii_stl(const std::string& stl_data) {
    StlParseResult result;

    // 1. File size validation
    if (stl_data.empty()) {
        result.error = "STL file is empty.";
        return result;
    }

    if (stl_data.size() > MAX_STL_FILE_SIZE) {
        result.error = "File size (" + std::to_string(stl_data.size()) +
                       " bytes) exceeds maximum upload limit of 20 MB.";
        return result;
    }

    // 2. Binary STL rejection
    std::string binary_reason;
    if (is_binary_stl(stl_data, binary_reason)) {
        result.error = binary_reason;
        return result;
    }

    // 3. Tokenize ASCII content
    std::string tokenize_err;
    std::vector<Token> tokens = tokenize(stl_data, tokenize_err);
    if (tokens.empty()) {
        result.error = tokenize_err;
        return result;
    }

    // 4. Validate header: must start with 'solid'
    if (to_lower(tokens[0].text) != "solid") {
        result.error = "Invalid STL format: ASCII STL must begin with keyword 'solid'.";
        return result;
    }

    size_t idx = 1;
    // Extract solid name (if present before first 'facet' or 'endsolid')
    std::string solid_name;
    while (idx < tokens.size()) {
        std::string lower_token = to_lower(tokens[idx].text);
        if (lower_token == "facet" || lower_token == "endsolid") {
            break;
        }
        if (!solid_name.empty()) solid_name += " ";
        solid_name += tokens[idx].text;
        ++idx;
    }
    result.model.name = solid_name.empty() ? "Unnamed Model" : solid_name;

    // 5. Parse facets
    bool found_endsolid = false;
    while (idx < tokens.size()) {
        std::string lower_token = to_lower(tokens[idx].text);

        if (lower_token == "endsolid") {
            found_endsolid = true;
            ++idx;
            break;
        }

        if (lower_token != "facet") {
            result.error = "Malformed STL on line " + std::to_string(tokens[idx].line) +
                           ": expected 'facet' or 'endsolid', got '" + tokens[idx].text + "'.";
            return result;
        }
        ++idx; // consume 'facet'

        // Expect 'normal'
        if (idx >= tokens.size() || to_lower(tokens[idx].text) != "normal") {
            result.error = "Malformed STL on line " + std::to_string(tokens[idx < tokens.size() ? idx : idx - 1].line) +
                           ": expected 'normal' after 'facet'.";
            return result;
        }
        ++idx; // consume 'normal'

        // Read normal vector (3 floats)
        Vector3 normal;
        for (int c = 0; c < 3; ++c) {
            if (idx >= tokens.size()) {
                result.error = "Incomplete facet normal: unexpected end of file.";
                return result;
            }
            float val = 0.0f;
            if (!parse_finite_float(tokens[idx].text, val)) {
                result.error = "Invalid numeric value (NaN, infinity, or non-number '" + tokens[idx].text +
                               "') in facet normal on line " + std::to_string(tokens[idx].line) + ".";
                return result;
            }
            if (c == 0) normal.x = val;
            else if (c == 1) normal.y = val;
            else normal.z = val;
            ++idx;
        }

        // Expect 'outer'
        if (idx >= tokens.size() || to_lower(tokens[idx].text) != "outer") {
            result.error = "Malformed STL on line " + std::to_string(tokens[idx < tokens.size() ? idx : idx - 1].line) +
                           ": expected 'outer' after facet normal.";
            return result;
        }
        ++idx;

        // Expect 'loop'
        if (idx >= tokens.size() || to_lower(tokens[idx].text) != "loop") {
            result.error = "Malformed STL on line " + std::to_string(tokens[idx < tokens.size() ? idx : idx - 1].line) +
                           ": expected 'loop' after 'outer'.";
            return result;
        }
        ++idx;

        // Read 3 vertices
        Vector3 vertices[3];
        for (int v = 0; v < 3; ++v) {
            if (idx >= tokens.size()) {
                result.error = "Incomplete triangle: unexpected end of file while reading vertices.";
                return result;
            }
            if (to_lower(tokens[idx].text) != "vertex") {
                result.error = "Incomplete triangle on line " + std::to_string(tokens[idx].line) +
                               ": expected 'vertex', got '" + tokens[idx].text + "'.";
                return result;
            }
            ++idx; // consume 'vertex'

            for (int c = 0; c < 3; ++c) {
                if (idx >= tokens.size()) {
                    result.error = "Incomplete vertex coordinates: unexpected end of file.";
                    return result;
                }
                float val = 0.0f;
                if (!parse_finite_float(tokens[idx].text, val)) {
                    result.error = "Invalid numeric value (NaN, infinity, or non-number '" + tokens[idx].text +
                                   "') in vertex coordinate on line " + std::to_string(tokens[idx].line) + ".";
                    return result;
                }
                if (c == 0) vertices[v].x = val;
                else if (c == 1) vertices[v].y = val;
                else vertices[v].z = val;
                ++idx;
            }
        }

        // Expect 'endloop'
        if (idx >= tokens.size()) {
            result.error = "Incomplete facet: unexpected end of file before 'endloop'.";
            return result;
        }
        if (to_lower(tokens[idx].text) != "endloop") {
            if (to_lower(tokens[idx].text) == "vertex") {
                result.error = "Malformed facet on line " + std::to_string(tokens[idx].line) +
                               ": facet has more than 3 vertices (only triangles supported).";
            } else {
                result.error = "Malformed facet on line " + std::to_string(tokens[idx].line) +
                               ": expected 'endloop', got '" + tokens[idx].text + "'.";
            }
            return result;
        }
        ++idx; // consume 'endloop'

        // Expect 'endfacet'
        if (idx >= tokens.size() || to_lower(tokens[idx].text) != "endfacet") {
            result.error = "Malformed facet on line " + std::to_string(tokens[idx < tokens.size() ? idx : idx - 1].line) +
                           ": expected 'endfacet'.";
            return result;
        }
        ++idx; // consume 'endfacet'

        result.model.triangles.push_back({normal, vertices[0], vertices[1], vertices[2]});
    }

    if (!found_endsolid) {
        result.error = "Malformed ASCII STL: missing closing 'endsolid' keyword.";
        return result;
    }

    // 6. Verify triangle count
    if (result.model.triangles.empty()) {
        result.error = "ASCII STL contains no triangles (empty geometry).";
        return result;
    }

    result.model.triangle_count = result.model.triangles.size();

    // 7. Calculate Bounding Box
    float min_x = std::numeric_limits<float>::infinity();
    float min_y = std::numeric_limits<float>::infinity();
    float min_z = std::numeric_limits<float>::infinity();
    float max_x = -std::numeric_limits<float>::infinity();
    float max_y = -std::numeric_limits<float>::infinity();
    float max_z = -std::numeric_limits<float>::infinity();

    for (const auto& tri : result.model.triangles) {
        const Vector3* verts[3] = {&tri.v1, &tri.v2, &tri.v3};
        for (int v = 0; v < 3; ++v) {
            min_x = std::min(min_x, verts[v]->x);
            min_y = std::min(min_y, verts[v]->y);
            min_z = std::min(min_z, verts[v]->z);
            max_x = std::max(max_x, verts[v]->x);
            max_y = std::max(max_y, verts[v]->y);
            max_z = std::max(max_z, verts[v]->z);
        }
    }

    result.model.bbox.min = {min_x, min_y, min_z};
    result.model.bbox.max = {max_x, max_y, max_z};
    result.model.bbox.size = {max_x - min_x, max_y - min_y, max_z - min_z};
    result.model.bbox.center = {
        (min_x + max_x) * 0.5f,
        (min_y + max_y) * 0.5f,
        (min_z + max_z) * 0.5f
    };

    result.success = true;
    return result;
}

std::string stl_to_json(const StlModel& model) {
    std::ostringstream json;
    json << std::fixed << std::setprecision(6);

    json << "{\n";
    json << "  \"status\": \"ok\",\n";
    json << "  \"format\": \"ASCII STL\",\n";
    json << "  \"name\": \"" << escape_json(model.name) << "\",\n";
    json << "  \"triangle_count\": " << model.triangle_count << ",\n";
    json << "  \"bounding_box\": {\n";
    json << "    \"min\": [" << model.bbox.min.x << ", " << model.bbox.min.y << ", " << model.bbox.min.z << "],\n";
    json << "    \"max\": [" << model.bbox.max.x << ", " << model.bbox.max.y << ", " << model.bbox.max.z << "],\n";
    json << "    \"size\": [" << model.bbox.size.x << ", " << model.bbox.size.y << ", " << model.bbox.size.z << "],\n";
    json << "    \"center\": [" << model.bbox.center.x << ", " << model.bbox.center.y << ", " << model.bbox.center.z << "]\n";
    json << "  },\n";

    // Flat vertex buffer: [x1, y1, z1, x2, y2, z2, x3, y3, z3, ...]
    json << "  \"vertices\": [";
    bool first = true;
    for (const auto& tri : model.triangles) {
        const Vector3* verts[3] = {&tri.v1, &tri.v2, &tri.v3};
        for (int v = 0; v < 3; ++v) {
            if (!first) json << ",";
            first = false;
            json << verts[v]->x << "," << verts[v]->y << "," << verts[v]->z;
        }
    }
    json << "],\n";

    // Flat normal buffer: repeated 3 times per triangle for Three.js BufferAttribute
    json << "  \"normals\": [";
    first = true;
    for (const auto& tri : model.triangles) {
        for (int v = 0; v < 3; ++v) {
            if (!first) json << ",";
            first = false;
            json << tri.normal.x << "," << tri.normal.y << "," << tri.normal.z;
        }
    }
    json << "]\n";
    json << "}\n";

    return json.str();
}

} // namespace geometry
} // namespace workbench
