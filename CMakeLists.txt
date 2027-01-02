cmake_minimum_required(VERSION 3.14)

project(ICPSFunctions LANGUAGES CXX)

# Build a shared Linux library
add_library(ICPSFunctions SHARED
    src/icps_functions.cpp
)

# Public header directory
target_include_directories(ICPSFunctions
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Compiler warnings
target_compile_options(ICPSFunctions
    PRIVATE
    -Wall
    -fmessage-length=0
)

# Output directory
set_target_properties(ICPSFunctions PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

set_target_properties(ICPSFunctions PROPERTIES
    WINDOWS_EXPORT_ALL_SYMBOLS ON
)