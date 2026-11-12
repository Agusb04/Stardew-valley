#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
JOBS="${JOBS:-$(nproc)}"

echo "==> Compilando cliente"
cmake -S "${ROOT_DIR}" -B "${ROOT_DIR}/build" \
  -DTALLER_CLIENT=ON \
  -DTALLER_EDITOR=ON \
  -DTALLER_REQUIRE_GUI=ON \
  -DTALLER_SERVER=OFF \
  -DTALLER_TESTS=OFF
cmake --build "${ROOT_DIR}/build" -j"${JOBS}"

echo "==> Compilando servidor y tests"
cmake -S "${ROOT_DIR}" -B "${ROOT_DIR}/build-server" \
  -DTALLER_SERVER=ON \
  -DTALLER_CLIENT=OFF \
  -DTALLER_EDITOR=OFF \
  -DTALLER_TESTS=ON
cmake --build "${ROOT_DIR}/build-server" -j"${JOBS}"

echo "==> Corriendo tests"
ctest --test-dir "${ROOT_DIR}/build-server" --output-on-failure
