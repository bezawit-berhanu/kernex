#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="${1:-build/linux-debug}"
"${BUILD_DIR}/kernex" --help >/dev/null
"${BUILD_DIR}/kernex" --version --json
"${BUILD_DIR}/kernex" status --json >/dev/null
"${BUILD_DIR}/kernex" diagnose --json >/dev/null
"${BUILD_DIR}/kernexd" --once --version
echo "Smoke test passed."
