# deps/CMakeLists.txt
cmake_minimum_required(VERSION 3.18)
project(depsLibrary LANGUAGES CXX)

# Specify C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# All dependency sources
add_library(depsLib INTERFACE)

# Specify include directories for consumers
target_include_directories(depsLib
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
