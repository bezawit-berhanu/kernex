#!/usr/bin/env bash
set -euo pipefail

PRESET="${1:-linux-debug}"
python3 scripts/check-includes.py
python3 scripts/check-fixtures.py
python3 scripts/init-db.py --db /tmp/kernex-verify.db
python3 scripts/verify-db.py --db /tmp/kernex-verify.db
rm -f /tmp/kernex-verify.db
cmake --preset "${PRESET}"
cmake --build --preset "${PRESET}"
ctest --preset "${PRESET}" --output-on-failure
./scripts/smoke-test.sh "build/${PRESET}"
