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

# Hardware Capability Detection test
add_executable(test_hardware
    test_hardware.cpp
    ../src/hardware_info.cpp
)

target_include_directories(test_hardware PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

if(WIN32)
    target_link_libraries(test_hardware PRIVATE ws2_32)
endif()

add_test(NAME HardwareTest COMMAND test_hardware)

# Neural Network Surrogate Inference Engine test
add_executable(test_neural_surrogate
    test_neural_surrogate.cpp
    ../src/neural_surrogate.cpp
)

target_include_directories(test_neural_surrogate PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

if(WIN32)
    target_link_libraries(test_neural_surrogate PRIVATE ws2_32)
endif()

add_test(NAME NeuralSurrogateTest COMMAND test_neural_surrogate)

# Neural Physics Training Pipeline test
add_executable(test_neural_training
    test_neural_training.cpp
    ../src/neural_training.cpp
    ../src/neural_surrogate.cpp
    ../src/thermal_fem.cpp
)

target_include_directories(test_neural_training PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

if(WIN32)
    target_link_libraries(test_neural_training PRIVATE ws2_32)
endif()

add_test(NAME NeuralTrainingTest COMMAND test_neural_training)

# Neural Network API Integration test
add_executable(test_neural_api
    test_neural_api.cpp
    ../src/neural_training.cpp
    ../src/neural_surrogate.cpp
    ../src/thermal_fem.cpp
)

target_include_directories(test_neural_api PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

if(WIN32)
    target_link_libraries(test_neural_api PRIVATE ws2_32)
endif()

add_test(NAME NeuralApiTest COMMAND test_neural_api)

# Embedded System Integration Mock Adapter & REST API test (Task E)
add_executable(test_embedded_workbench
    test_embedded_workbench.cpp
    ../src/embedded_workbench.cpp
)

target_include_directories(test_embedded_workbench PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

if(WIN32)
    target_link_libraries(test_embedded_workbench PRIVATE ws2_32)
endif()

add_test(NAME EmbeddedWorkbenchTest COMMAND test_embedded_workbench)

# Scalar Backpropagation Benchmark test (Task F)
add_executable(test_scalar_backprop
    test_scalar_backprop.cpp
    ../src/scalar_backprop.cpp
)

target_include_directories(test_scalar_backprop PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

if(WIN32)
    target_link_libraries(test_scalar_backprop PRIVATE ws2_32)
endif()

add_test(NAME ScalarBackpropTest COMMAND test_scalar_backprop)

# Scalar Backpropagation REST API Integration test (Task F)
add_executable(test_scalar_backprop_api
    test_scalar_backprop_api.cpp
    ../src/scalar_backprop.cpp
)

target_include_directories(test_scalar_backprop_api PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

if(WIN32)
    target_link_libraries(test_scalar_backprop_api PRIVATE ws2_32)
endif()

add_test(NAME ScalarBackpropApiTest COMMAND test_scalar_backprop_api)


