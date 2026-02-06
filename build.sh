#!/bin/bash

# Build script for CFG and Dominator Analysis Tool
# Usage: ./build.sh [clean|release|debug]

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"

# Parse arguments
BUILD_TYPE="Release"
CLEAN=false

for arg in "$@"; do
    case $arg in
        clean)
            CLEAN=true
            ;;
        debug)
            BUILD_TYPE="Debug"
            ;;
        release)
            BUILD_TYPE="Release"
            ;;
        *)
            echo "Unknown argument: $arg"
            echo "Usage: $0 [clean|release|debug]"
            exit 1
            ;;
    esac
done

# Clean build directory if requested
if [ "$CLEAN" = true ]; then
    echo "Cleaning build directory..."
    rm -rf "$BUILD_DIR"
fi

# Create build directory
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Configure with CMake
echo "Configuring with CMake (Build type: $BUILD_TYPE)..."
cmake -DCMAKE_BUILD_TYPE="$BUILD_TYPE" ..

# Build
echo "Building..."
cmake --build . -j$(nproc)

echo ""
echo "Build complete!"
echo "Executable: $BUILD_DIR/bin/cfg-dom-analyzer"
echo ""
echo "Usage examples:"
echo "  ./build/bin/cfg-dom-analyzer input.ll -task=all"
echo "  ./build/bin/cfg-dom-analyzer input.ll -task=cfg -graphs"
echo "  ./build/bin/cfg-dom-analyzer input.ll -o output.txt"
