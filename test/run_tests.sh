#!/usr/bin/env bash
set -e

SCRIPT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
REPO_ROOT="${SCRIPT_DIR}/.."
BUILD_DIR="${REPO_ROOT}/build"

echo "=== Chimatools Test Runner ==="

# Build if test binaries don't exist
if [[ ! -f "${BUILD_DIR}/test/chima_test" || ! -f "${BUILD_DIR}/test/chima_cpp_test" || ! -f "${BUILD_DIR}/chima-write" || ! -f "${BUILD_DIR}/chima-read" ]]; then
  echo "Building binaries..."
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
echo "--- Running CLI Write Tests (chima-write) ---"
CLI_TEST_OUT="${BUILD_DIR}/cli_test_out.chima"
"${BUILD_DIR}/chima-write" --basedir "${REPO_ROOT}" --output "${CLI_TEST_OUT}" "${SCRIPT_DIR}/cli_test.conf"
test -f "${CLI_TEST_OUT}"
echo "chima-write passed successfully!"

echo ""
echo "--- Running CLI Read Tests (chima-read) ---"
echo ">> Inspect info:"
"${BUILD_DIR}/chima-read" "${CLI_TEST_OUT}"

echo ">> Export JSON:"
JSON_OUT="${BUILD_DIR}/cli_test_out.json"
"${BUILD_DIR}/chima-read" --json "${JSON_OUT}" "${CLI_TEST_OUT}"
test -f "${JSON_OUT}"
test -s "${JSON_OUT}"

echo ">> Extract Atlas Image:"
PNG_OUT="${BUILD_DIR}/cli_test_atlas.png"
"${BUILD_DIR}/chima-read" -e "${PNG_OUT}" "${CLI_TEST_OUT}"
test -f "${PNG_OUT}"
test -s "${PNG_OUT}"

echo ">> Extract Individual Sprites:"
SPRITES_DIR="${BUILD_DIR}/cli_extracted_sprites"
mkdir -p "${SPRITES_DIR}"
"${BUILD_DIR}/chima-read" -s "${SPRITES_DIR}" "${CLI_TEST_OUT}"
test -f "${SPRITES_DIR}/chimata.png"
test -f "${SPRITES_DIR}/keiki_hello_frame0.png"

# Cleanup
rm -f "${CLI_TEST_OUT}" "${JSON_OUT}" "${PNG_OUT}"
rm -rf "${SPRITES_DIR}"
echo "chima-read passed successfully!"

echo ""
echo "All C, C++, and CLI tests passed successfully!"
