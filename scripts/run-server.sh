#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PORT="${1:-1234}"

cd "${ROOT_DIR}/build-server"
exec ./taller_server "${PORT}"
