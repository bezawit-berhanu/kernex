# Development Setup Guide (KX-07)

## Prerequisites

### Linux (Primary Prototype Target)
- GCC >= 11 or Clang >= 14 (C++20)
- CMake >= 3.21
- Ninja >= 1.11
- Python >= 3.10 (optional, for `scripts/init-db.py`)

### Windows (Portable Core & Readiness)
- MinGW-w64 GCC, Clang, or MSVC (C++20)
- CMake >= 3.21
- Ninja >= 1.11

## Build, Run, and Test

```bash
# Configure & build
cmake --preset linux-debug
cmake --build --preset linux-debug

# Run all unit and smoke tests
ctest --preset linux-debug --output-on-failure

# Run CLI
./build/linux-debug/kernex --help
./build/linux-debug/kernex --version
./build/linux-debug/kernex status --json
./build/linux-debug/kernex diagnose --export diag-bundle.json
```

## Non-Goals (Current Baseline)
- No transparent OS page-fault interception.
- No automated swap/zram/sysctl modification.
- No remote-memory peer transfer (Sprint 4+).
