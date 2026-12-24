#!/usr/bin/env bash
# Build the WASM modules for the standalone viewers.
# The committed js/ssv_* come from Emscripten 7.0.5; CI compares them byte for byte
# with this, run from the repository root:
#   docker run --rm -v "$PWD:/src" -u "$(id -u):$(id -g)" emscripten/emsdk:7.0.5 bash viewer/build.sh
# An activated emsdk (emcc / emcmake on PATH) also works.
#
# Usage: ./build.sh [ssv_wasm | ssv_telemetry]   (default: both)
set -euo pipefail
cd "$(dirname "$0")"

BUILD_DIR=build
emcmake cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
if [ $# -gt 0 ]; then
  cmake --build "$BUILD_DIR" --target "$1" -j
else
  cmake --build "$BUILD_DIR" -j
fi

echo "Built js/*.wasm"
