cmake_minimum_required(VERSION 3.20)
project(CFGDomAnalysis)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wconversion
        -Wunused
    )
endif()


find_package(fmt REQUIRED)

# Find LLVM
find_package(LLVM REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "LLVM_DIR: ${LLVM_DIR}")

include_directories(${LLVM_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

# Create executable
add_executable(cfg-dom-analyzer
    src/main.cpp
    src/CFGBuilder.cpp
    src/DominatorAnalysis.cpp
    src/GraphvizExporter.cpp
)

# Map required components
llvm_map_components_to_libnames(llvm_libs
    support
    core
    irreader
    analysis
)

target_link_libraries(cfg-dom-analyzer PRIVATE ${llvm_libs} fmt::fmt)

# Proper RPATH for Homebrew LLVM
set_target_properties(cfg-dom-analyzer PROPERTIES
    BUILD_RPATH "${LLVM_LIBRARY_DIRS}"
    INSTALL_RPATH "${LLVM_LIBRARY_DIRS}"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
