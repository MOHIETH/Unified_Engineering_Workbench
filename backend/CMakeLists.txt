# Backend CMakeLists.txt
cmake_minimum_required(VERSION 3.20)

# Backend executable
add_executable(workbench_backend
    src/main.cpp
    src/stl_parser.cpp
    src/csv_parser.cpp
    src/thermal_fem.cpp
    src/parallel_benchmark.cpp
    src/hardware_info.cpp
    src/neural_surrogate.cpp
    src/neural_training.cpp
    src/embedded_workbench.cpp
    src/scalar_backprop.cpp
)

# Header include paths
target_include_directories(workbench_backend PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link Windows Socket library for networking
if(WIN32)
    target_link_libraries(workbench_backend PRIVATE ws2_32)
endif()

# Build automated tests
enable_testing()
add_subdirectory(tests)
