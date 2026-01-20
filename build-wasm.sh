#!/bin/bash
# Build MuJoCo for WebAssembly using Emscripten
#
# Usage: ./build-wasm.sh [clean]
#   clean - Remove build directory before building

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build_wasm"
EMSDK_DIR="${EMSDK:-$HOME/emsdk}"

# Check for clean argument
if [ "$1" = "clean" ]; then
    echo "Cleaning build directory..."
    rm -rf "${BUILD_DIR}"
fi

# Check if emsdk exists
if [ ! -f "${EMSDK_DIR}/emsdk_env.sh" ]; then
    echo "Error: Emscripten SDK not found at ${EMSDK_DIR}"
    echo "Please set EMSDK environment variable or install emsdk at ~/emsdk"
    exit 1
fi

# Source Emscripten environment
echo "Sourcing Emscripten environment from ${EMSDK_DIR}..."
source "${EMSDK_DIR}/emsdk_env.sh"

# Verify emcc is available
if ! command -v emcc &> /dev/null; then
    echo "Error: emcc not found after sourcing emsdk_env.sh"
    exit 1
fi

echo "Using Emscripten version: $(emcc --version | head -1)"

# Create build directory
mkdir -p "${BUILD_DIR}"
cd "${BUILD_DIR}"

# Configure with CMake using Emscripten toolchain
echo ""
echo "Configuring CMake for WebAssembly..."
echo ""

emcmake cmake .. \
    -DCMAKE_BUILD_TYPE=MinSizeRel \
    -DMUJOCO_BUILD_EXAMPLES=OFF \
    -DMUJOCO_BUILD_SIMULATE=OFF \
    -DMUJOCO_BUILD_TESTS=OFF \
    -DMUJOCO_BUILD_RENDERING=OFF \
    -DMUJOCO_ENABLE_AVX=OFF \
    -DMUJOCO_ENABLE_AVX_INTRINSICS=OFF \
    -DBUILD_SHARED_LIBS=OFF

# Build
echo ""
echo "Building MuJoCo for WebAssembly..."
echo ""

emmake make -j$(nproc)

# Report results
echo ""
echo "=========================================="
echo "Build complete!"
echo "=========================================="
echo ""
echo "Output files:"
ls -lh "${BUILD_DIR}/lib/"*.a 2>/dev/null || echo "  (no .a files)"
echo ""
echo "Library size:"
if [ -f "${BUILD_DIR}/lib/libmujoco.a" ]; then
    ls -lh "${BUILD_DIR}/lib/libmujoco.a"
fi
