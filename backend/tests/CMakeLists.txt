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
