#!/bin/bash
# Genji Monogatari - Linux/WSL build script
# Note: This is a Windows-only application, but CMake can verify configuration on Linux

set -e

echo "[*] Genji Monogatari Build Script (Linux/WSL)"
echo ""

BUILD_TYPE="${1:-Release}"
CLEAN="${2:-}"

if [[ "$CLEAN" == "--clean" ]]; then
    echo "[*] Cleaning previous build..."
    rm -rf build CMakeCache.txt
fi

mkdir -p build
cd build

echo "[*] Configuring CMake..."
cmake \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_CXX_COMPILER=g++ \
    -DCMAKE_C_COMPILER=gcc \
    ..

echo "[*] Build configuration successful"
echo "[*] Note: This is a Windows-only application"
echo "[*] To build on Windows, use: build.cmd"
