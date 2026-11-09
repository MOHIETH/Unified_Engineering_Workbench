cmake_minimum_required(VERSION 3.20)
project(UnifiedEngineeringWorkbench VERSION 0.1.0 LANGUAGES CXX)

# Enforce C++17 standard across the entire project
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable common compiler warnings
if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -pedantic)
    if(MINGW)
        add_link_options(-static)
    endif()
endif()

# Enable testing from root build directory
enable_testing()

# Backend C++ Engine
add_subdirectory(backend)
