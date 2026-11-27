#!/usr/bin/env bash
set -euo pipefail

PRESET="${1:-linux-debug}"
cmake --preset "${PRESET}"
cmake --build --preset "${PRESET}"
