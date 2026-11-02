# Backend Tests CMakeLists.txt
cmake_minimum_required(VERSION 3.20)

# Health check test
add_executable(backend_tests
    test_health.cpp
)

target_include_directories(backend_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

if(WIN32)
    target_link_libraries(backend_tests PRIVATE ws2_32)
endif()

add_test(NAME HealthCheckTest COMMAND backend_tests)

# ASCII STL Parser test
add_executable(test_stl_parser
    test_stl_parser.cpp
    ../src/stl_parser.cpp
)

target_include_directories(test_stl_parser PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

if(WIN32)
    target_link_libraries(test_stl_parser PRIVATE ws2_32)
endif()

add_test(NAME StlParserTest COMMAND test_stl_parser)

# Temperature CSV Parser test
add_executable(test_csv_parser
    test_csv_parser.cpp
    ../src/csv_parser.cpp
)

target_include_directories(test_csv_parser PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

if(WIN32)
    target_link_libraries(test_csv_parser PRIVATE ws2_32)
endif()

add_test(NAME CsvParserTest COMMAND test_csv_parser)

# 1D Thermal FEM Solver test
add_executable(test_thermal_fem
    test_thermal_fem.cpp
    ../src/thermal_fem.cpp
)

target_include_directories(test_thermal_fem PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

if(WIN32)
    target_link_libraries(test_thermal_fem PRIVATE ws2_32)
endif()

add_test(NAME ThermalFemTest COMMAND test_thermal_fem)

# Multicore Parallel Benchmark test
add_executable(test_parallel_benchmark
    test_parallel_benchmark.cpp
    ../src/parallel_benchmark.cpp
    ../src/thermal_fem.cpp
)

target_include_directories(test_parallel_benchmark PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

if(WIN32)
    target_link_libraries(test_parallel_benchmark PRIVATE ws2_32)
endif()

add_test(NAME ParallelBenchmarkTest COMMAND test_parallel_benchmark)
