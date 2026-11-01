// ============================================================================
// Unified Engineering Workbench - Temperature CSV Parser Header
//
// Purpose: Declares data structures and validation functions for parsing
//          temperature point-cloud CSV files in C++17.
//
// Expected CSV format (exact column order required):
//   node_id,x_m,y_m,z_m,temperature_C
//
// Units:
//   x_m, y_m, z_m  — metres (floating-point)
//   temperature_C   — degrees Celsius (floating-point)
//   node_id         — positive integer, must be unique
//
// Limits:
//   Maximum file size : 10 MB
//   Maximum node count: 50 000 nodes
// ============================================================================

#ifndef WORKBENCH_CSV_PARSER_HPP
#define WORKBENCH_CSV_PARSER_HPP

#include <string>
#include <vector>
#include <cstddef>

namespace workbench {
namespace thermal {

// Maximum allowed CSV upload size: 10 Megabytes
constexpr size_t MAX_CSV_FILE_SIZE = 10 * 1024 * 1024;

// Maximum number of nodes accepted in one dataset
constexpr size_t MAX_CSV_NODE_COUNT = 50000;

// Required CSV header (exact string, including column order)
constexpr const char* REQUIRED_CSV_HEADER = "node_id,x_m,y_m,z_m,temperature_C";

// One validated temperature measurement node
struct ThermalNode {
    int         node_id     = 0;
    double      x           = 0.0;  // metres
    double      y           = 0.0;  // metres
    double      z           = 0.0;  // metres
    double      temperature = 0.0;  // degrees Celsius
};

// Coordinate and temperature bounds computed from the dataset
struct ThermalBounds {
    double min_x    =  0.0;
    double max_x    =  0.0;
    double min_y    =  0.0;
    double max_y    =  0.0;
    double min_z    =  0.0;
    double max_z    =  0.0;
    double min_temp =  0.0;
    double max_temp =  0.0;
};

// Aggregated result returned by parse_temperature_csv
struct CsvParseResult {
    bool                    success = false;
    std::string             error;
    std::vector<ThermalNode> nodes;
    ThermalBounds           bounds;
    size_t                  node_count = 0;
};

// Parses and strictly validates a temperature CSV file.
// Rejects empty files, header-only files, incorrect/missing columns,
// malformed rows, duplicate node IDs, and non-finite numeric values.
CsvParseResult parse_temperature_csv(const std::string& csv_data);

// Serializes a valid CsvParseResult into JSON for API delivery.
std::string csv_to_json(const CsvParseResult& result);

} // namespace thermal
} // namespace workbench

#endif // WORKBENCH_CSV_PARSER_HPP
