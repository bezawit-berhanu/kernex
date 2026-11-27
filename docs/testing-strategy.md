# Testing Strategy (KX-06)

1. **Deterministic Unit Tests** (`tests/unit/`):
   - Zero-dependency C++20 harness (`tests/test_framework.hpp`).
   - Uses `FakeClock` for deterministic monotonic interval and staleness testing.
   - Uses realistic `tests/fixtures/` procfs trees and fault-injection strings (empty, truncated, malformed, overflow, wrong units).
2. **Smoke Tests** (`tests/smoke/`):
   - Exercises `kernex` CLI router (`status --json`, `diagnose --json`).
3. **CI Matrix** (`.github/workflows/ci.yml`):
   - `ubuntu-latest` (`linux-debug`, `linux-release`) + CLI smoke checks.
   - `windows-latest` (`windows-debug`).
