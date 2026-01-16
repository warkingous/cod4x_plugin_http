#!/bin/bash
# Build script for Linux

set -e

echo "Building cod4x_http_plugin..."

# Check if CMake is available
if command -v cmake &> /dev/null; then
    echo "Using CMake..."
    if [ -d "build" ]; then
        rm -rf build
    fi
    mkdir build
    cd build
    cmake ..
    cmake --build .
    echo ""
    echo "Build complete! Output: build/cod4x_http_plugin.so"
    cd ..
# Fallback to Make
elif command -v make &> /dev/null; then
    echo "Using Make..."
    make clean
    make
    echo ""
    echo "Build complete! Output: cod4x_http_plugin.so"
else
    echo "Error: Neither CMake nor Make found. Please install one of them."
    exit 1
fi

