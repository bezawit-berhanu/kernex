#!/usr/bin/env bash
set -euo pipefail

PRESET="${1:-linux-debug}"
ctest --preset "${PRESET}" --output-on-failure
