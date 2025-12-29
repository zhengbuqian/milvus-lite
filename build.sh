#!/bin/bash
# Build script for milvus-lite using pre-built milvus

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

# Check if MILVUS_DIR is set
if [ -z "${MILVUS_DIR}" ]; then
    # Try to auto-detect milvus directory
    if [ -d "${HOME}/milvus/internal/core" ]; then
        MILVUS_DIR="${HOME}/milvus"
    else
        echo "Error: MILVUS_DIR is not set and could not auto-detect milvus directory."
        echo "Please set MILVUS_DIR to point to a fully built milvus repository."
        echo ""
        echo "Usage:"
        echo "  export MILVUS_DIR=/path/to/milvus"
        echo "  ./build.sh"
        exit 1
    fi
fi

# Check if milvus is built
if [ ! -f "${MILVUS_DIR}/internal/core/output/lib/libmilvus_core.so" ]; then
    echo "Error: Milvus does not appear to be built."
    echo "Expected to find: ${MILVUS_DIR}/internal/core/output/lib/libmilvus_core.so"
    echo ""
    echo "Please build milvus first using:"
    echo "  cd ${MILVUS_DIR}"
    echo "  ./compile.sh compile-no-ut"
    exit 1
fi

# Check if plan-parser-so is built
if [ ! -f "${MILVUS_DIR}/internal/core/output/lib/libmilvus-planparser.so" ]; then
    echo "Error: Plan parser not found."
    echo "Expected to find: ${MILVUS_DIR}/internal/core/output/lib/libmilvus-planparser.so"
    echo ""
    echo "Please build the plan parser first using:"
    echo "  cd ${MILVUS_DIR}"
    echo "  make plan-parser-so"
    exit 1
fi

echo "Using milvus from: ${MILVUS_DIR}"

# Create build directory
mkdir -p "${BUILD_DIR}"
cd "${BUILD_DIR}"

# Set up library path for conan packages
export LD_LIBRARY_PATH="${MILVUS_DIR}/cmake_build/lib:${MILVUS_DIR}/internal/core/output/lib:${LD_LIBRARY_PATH}"

# Set module path to find conan packages
CMAKE_MODULE_PATH="${MILVUS_DIR}/cmake_build"

# Run CMake
echo "Configuring..."
cmake -DMILVUS_DIR="${MILVUS_DIR}" \
      -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}" \
      -DENABLE_UNIT_TESTS="${ENABLE_UNIT_TESTS:-ON}" \
      -DCMAKE_MODULE_PATH="${CMAKE_MODULE_PATH}" \
      ..

# Build
echo "Building..."
make -j$(nproc)

echo ""
echo "Build successful!"
echo "Binary: ${BUILD_DIR}/lib/milvus"
echo ""
echo "To run milvus-lite:"
echo "  export LD_LIBRARY_PATH=${MILVUS_DIR}/cmake_build/lib:${MILVUS_DIR}/internal/core/output/lib:\$LD_LIBRARY_PATH"
echo "  ${BUILD_DIR}/lib/milvus"
