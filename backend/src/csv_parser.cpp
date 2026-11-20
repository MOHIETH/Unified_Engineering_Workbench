// ============================================================================
// Unified Engineering Workbench - Temperature CSV Parser Implementation
//
// Purpose: Implements strict parsing and validation for temperature point-cloud
//          CSV files. No external runtime dependencies.
//
// Format:  node_id,x_m,y_m,z_m,temperature_C
//          Header row is required and must match exact column names and order.
//          All values are comma-separated.
// ============================================================================

#include "csv_parser.hpp"

#include <sstream>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <limits>
#include <iomanip>
#include <unordered_set>

namespace workbench {
namespace thermal {

namespace {

// ---------------------------------------------------------------------------
// Helper: trim leading and trailing whitespace (including \r and \n)
// ---------------------------------------------------------------------------
std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && (std::isspace(static_cast<unsigned char>(s[start])) != 0)) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (std::isspace(static_cast<unsigned char>(s[end - 1])) != 0)) {
        --end;
    }
    return s.substr(start, end - start);
}

// ---------------------------------------------------------------------------
// Helper: split a line by comma into fields, accounting for trailing/empty fields
// ---------------------------------------------------------------------------
std::vector<std::string> split_csv_line(const std::string& line) {
    std::vector<std::string> fields;
    size_t start = 0;
    while (start <= line.size()) {
        size_t comma = line.find(',', start);
        if (comma == std::string::npos) {
            fields.push_back(trim(line.substr(start)));
            break;
        } else {
            fields.push_back(trim(line.substr(start, comma - start)));
            start = comma + 1;
        }
    }
    return fields;
}

// ---------------------------------------------------------------------------
// Helper: safely parse a finite double; rejects NaN, infinity, empty, and text
// ---------------------------------------------------------------------------
bool parse_finite_double(const std::string& token, double& out_val) {
    if (token.empty()) return false;
    char* endptr = nullptr;
    out_val = std::strtod(token.c_str(), &endptr);
    if (endptr == token.c_str() || *endptr != '\0') {
        return false;
    }
    if (std::isnan(out_val) || std::isinf(out_val)) {
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Helper: safely parse a positive integer node_id (1 .. 2147483647)
// ---------------------------------------------------------------------------
bool parse_node_id(const std::string& token, int& out_val) {
    if (token.empty()) return false;
    // Check that all characters are digits (disallow negative, +, or float decimals)
    for (char c : token) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    char* endptr = nullptr;
    long val = std::strtol(token.c_str(), &endptr, 10);
    if (endptr == token.c_str() || *endptr != '\0') {
        return false;
    }
    if (val <= 0 || val > 2147483647L) {
        return false;
    }
    out_val = static_cast<int>(val);
    return true;
}

} // anonymous namespace

// ============================================================================
// parse_temperature_csv
// ============================================================================
CsvParseResult parse_temperature_csv(const std::string& csv_data) {
    CsvParseResult result;

    // ------------------------------------------------------------------
    // 1. File-size guard
    // ------------------------------------------------------------------
    if (csv_data.empty()) {
        result.error = "CSV file is empty.";
        return result;
    }

    if (csv_data.size() > MAX_CSV_FILE_SIZE) {
        result.error = "File size (" + std::to_string(csv_data.size()) +
                       " bytes) exceeds the maximum allowed limit of 10 MB.";
        return result;
    }

    // ------------------------------------------------------------------
    // 2. Split into lines
    // ------------------------------------------------------------------
    std::vector<std::string> lines;
    {
        std::istringstream ss(csv_data);
        std::string line;
        while (std::getline(ss, line)) {
            lines.push_back(line);
        }
    }

    // Collect non-blank lines (preserving original 1-based line numbers)
    std::vector<std::pair<size_t, std::string>> data_lines;
    for (size_t i = 0; i < lines.size(); ++i) {
        std::string t = trim(lines[i]);
        if (!t.empty()) {
            data_lines.push_back({i + 1, t});
        }
    }

    if (data_lines.empty()) {
        result.error = "CSV file contains no data (all lines are blank).";
        return result;
    }

    // ------------------------------------------------------------------
    // 3. Validate header row (exact match on columns and order)
    // ------------------------------------------------------------------
    auto header_fields = split_csv_line(data_lines[0].second);
    if (header_fields.size() != 5) {
        if (header_fields.size() < 5) {
            result.error = "CSV header has missing columns: expected 5 columns ('node_id,x_m,y_m,z_m,temperature_C'), but found " +
                           std::to_string(header_fields.size()) + ".";
        } else {
            result.error = "CSV header has extra columns: expected 5 columns ('node_id,x_m,y_m,z_m,temperature_C'), but found " +
                           std::to_string(header_fields.size()) + ".";
        }
        return result;
    }

    const std::vector<std::string> expected_cols = {"node_id", "x_m", "y_m", "z_m", "temperature_C"};
    for (size_t col = 0; col < 5; ++col) {
        if (header_fields[col] != expected_cols[col]) {
            result.error = "CSV header column " + std::to_string(col + 1) + " mismatch: expected '" +
                           expected_cols[col] + "', got '" + header_fields[col] +
                           "'. Header columns must appear in exact order: node_id,x_m,y_m,z_m,temperature_C.";
            return result;
        }
    }

    // ------------------------------------------------------------------
    // 4. Require at least one data row after the header
    // ------------------------------------------------------------------
    if (data_lines.size() < 2) {
        result.error = "CSV file contains only a header row with no data nodes.";
        return result;
    }

    // Check node-count limit against raw rows before processing
    if (data_lines.size() - 1 > MAX_CSV_NODE_COUNT) {
        result.error = "Dataset contains " + std::to_string(data_lines.size() - 1) +
                       " data rows, which exceeds the maximum allowed limit of " +
                       std::to_string(MAX_CSV_NODE_COUNT) + " nodes.";
        return result;
    }

    // ------------------------------------------------------------------
    // 5. Parse each data row
    // ------------------------------------------------------------------
    std::unordered_set<int> seen_ids;
    result.nodes.reserve(data_lines.size() - 1);

    double min_x    =  std::numeric_limits<double>::infinity();
    double max_x    = -std::numeric_limits<double>::infinity();
    double min_y    =  std::numeric_limits<double>::infinity();
    double max_y    = -std::numeric_limits<double>::infinity();
    double min_z    =  std::numeric_limits<double>::infinity();
    double max_z    = -std::numeric_limits<double>::infinity();
    double min_temp =  std::numeric_limits<double>::infinity();
    double max_temp = -std::numeric_limits<double>::infinity();

    for (size_t di = 1; di < data_lines.size(); ++di) {
        size_t line_no = data_lines[di].first;
        const std::string& raw = data_lines[di].second;

        auto fields = split_csv_line(raw);

        // Exactly 5 columns expected
        if (fields.size() != 5) {
            if (fields.size() < 5) {
                result.error = "Row " + std::to_string(line_no) +
                               ": missing fields (expected 5, got " +
                               std::to_string(fields.size()) + ").";
            } else {
                result.error = "Row " + std::to_string(line_no) +
                               ": extra fields (expected 5, got " +
                               std::to_string(fields.size()) + ").";
            }
            result.nodes.clear();
            return result;
        }

        // --- node_id ---
        int node_id = 0;
        if (!parse_node_id(fields[0], node_id)) {
            result.error = "Row " + std::to_string(line_no) +
                           ": invalid node_id '" + fields[0] +
                           "'. node_id must be a positive integer.";
            result.nodes.clear();
            return result;
        }

        if (seen_ids.count(node_id)) {
            result.error = "Row " + std::to_string(line_no) +
                           ": duplicate node_id " + std::to_string(node_id) + ".";
            result.nodes.clear();
            return result;
        }
        seen_ids.insert(node_id);

        // --- x_m ---
        double x = 0.0;
        if (!parse_finite_double(fields[1], x)) {
            result.error = "Row " + std::to_string(line_no) +
                           ": invalid x_m value '" + fields[1] +
                           "'. Must be a finite real number.";
            result.nodes.clear();
            return result;
        }

        // --- y_m ---
        double y = 0.0;
        if (!parse_finite_double(fields[2], y)) {
            result.error = "Row " + std::to_string(line_no) +
                           ": invalid y_m value '" + fields[2] +
                           "'. Must be a finite real number.";
            result.nodes.clear();
            return result;
        }

        // --- z_m ---
        double z = 0.0;
        if (!parse_finite_double(fields[3], z)) {
            result.error = "Row " + std::to_string(line_no) +
                           ": invalid z_m value '" + fields[3] +
                           "'. Must be a finite real number.";
            result.nodes.clear();
            return result;
        }

        // --- temperature_C ---
        double temp = 0.0;
        if (!parse_finite_double(fields[4], temp)) {
            result.error = "Row " + std::to_string(line_no) +
                           ": invalid temperature_C value '" + fields[4] +
                           "'. Must be a finite real number.";
            result.nodes.clear();
            return result;
        }

        // Accumulate bounds
        min_x    = std::min(min_x,    x);
        max_x    = std::max(max_x,    x);
        min_y    = std::min(min_y,    y);
        max_y    = std::max(max_y,    y);
        min_z    = std::min(min_z,    z);
        max_z    = std::max(max_z,    z);
        min_temp = std::min(min_temp, temp);
        max_temp = std::max(max_temp, temp);

        result.nodes.push_back({node_id, x, y, z, temp});
    }

    result.node_count      = result.nodes.size();
    result.bounds.min_x    = min_x;
    result.bounds.max_x    = max_x;
    result.bounds.min_y    = min_y;
    result.bounds.max_y    = max_y;
    result.bounds.min_z    = min_z;
    result.bounds.max_z    = max_z;
    result.bounds.min_temp = min_temp;
    result.bounds.max_temp = max_temp;
    result.success         = true;
    return result;
}

// ============================================================================
// csv_to_json
// ============================================================================
std::string csv_to_json(const CsvParseResult& result) {
    std::ostringstream json;
    json << std::fixed << std::setprecision(6);

    json << "{\n";
    json << "  \"status\": \"ok\",\n";
    json << "  \"format\": \"Temperature CSV\",\n";
    json << "  \"node_count\": " << result.node_count << ",\n";
    json << "  \"min_temp\": "   << result.bounds.min_temp << ",\n";
    json << "  \"max_temp\": "   << result.bounds.max_temp << ",\n";

    json << "  \"bounds\": {\n";
    json << "    \"min_x\": "    << result.bounds.min_x    << ",\n";
    json << "    \"max_x\": "    << result.bounds.max_x    << ",\n";
    json << "    \"min_y\": "    << result.bounds.min_y    << ",\n";
    json << "    \"max_y\": "    << result.bounds.max_y    << ",\n";
    json << "    \"min_z\": "    << result.bounds.min_z    << ",\n";
    json << "    \"max_z\": "    << result.bounds.max_z    << ",\n";
    json << "    \"min_temp\": " << result.bounds.min_temp << ",\n";
    json << "    \"max_temp\": " << result.bounds.max_temp << "\n";
    json << "  },\n";

    json << "  \"nodes\": [\n";
    for (size_t i = 0; i < result.nodes.size(); ++i) {
        const auto& n = result.nodes[i];
        json << "    {\"node_id\":" << n.node_id
             << ",\"x\":"           << n.x
             << ",\"y\":"           << n.y
             << ",\"z\":"           << n.z
             << ",\"temperature\":" << n.temperature
             << "}";
        if (i + 1 < result.nodes.size()) json << ",";
        json << "\n";
    }
    json << "  ]\n";
    json << "}\n";

    return json.str();
}

} // namespace thermal
} // namespace workbench
