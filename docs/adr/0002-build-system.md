# ADR-0002: Build System and Dependency Management (CMake + Presets)

- **Status**: Accepted
- **Date**: 2026-11-27
- **Backlog**: KX-02, KX-03
- **SRS**: NFR-MNT-004

## Context
KERNEX must build reproducibly on Linux and Windows with debug/release profiles, compiler warning enforcement, and pinned dependencies.

## Decision
Use **CMake (>= 3.21)** with **Ninja** and `CMakePresets.json` (`linux-debug`, `linux-release`, `windows-debug`, `windows-release`), plus pinned vendored C dependencies (SQLite3 amalgamation) with documented versions and licenses.

## Alternatives Considered
1. **Handwritten Makefiles**: Not portable to Windows without MSYS/WSL.
2. **Meson**: Viable, but CMake has broader IDE, presets, and Windows/Linux CI support.

## Consequences
- Single build definition across Linux and Windows.
- All third-party dependencies are explicitly pinned and auditable.
