#!/usr/bin/env bash
set -e

SCRIPT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
REPO_ROOT="${SCRIPT_DIR}/.."
BUILD_DIR="${REPO_ROOT}/build"

echo "=== Chimatools Test Runner ==="

# Build if test binaries don't exist
if [[ ! -f "${BUILD_DIR}/test/chima_test" || ! -f "${BUILD_DIR}/test/chima_cpp_test" ]]; then
  echo "Building test binaries..."
  cmake -B "${BUILD_DIR}" -S "${REPO_ROOT}" -DCHIMA_BUILD_TESTS=ON
  cmake --build "${BUILD_DIR}"
fi

echo ""
echo "--- Running C Tests (munit) ---"
"${BUILD_DIR}/test/chima_test"

echo ""
echo "--- Running C++ Tests (wrapper assertions) ---"
"${BUILD_DIR}/test/chima_cpp_test"

echo ""
echo "All C and C++ tests passed successfully!"
