# ADR-0001: Implementation Language (C++20)

- **Status**: Accepted
- **Date**: 2026-11-27
- **Backlog**: KX-02, KX-03
- **SRS**: Section 3.6 (Design Constraints)

## Context
KERNEX requires low-overhead systems monitoring, deterministic memory footprint (bounded ring buffers, zero hidden GC pauses), direct Linux `procfs`/`sysfs` parsing, future C-ABI interoperability for kernel/driver experiments, and cross-platform compilation on Linux and Windows.

## Decision
Use **C++20** with strict compiler warnings (`-Wall -Wextra -Wpedantic -Werror`), RAII resource ownership, and `std::string_view`/`std::span` for zero-copy parsing.

## Alternatives Considered
1. **Rust**: Strong memory safety, but C/kernel header interop and Windows WDK integration require additional FFI layers.
2. **Go / Python**: Unsuitable for a low-overhead memory-pressure daemon due to garbage collection and runtime memory footprint.

## Consequences
- Predictable memory usage and direct C ABI compatibility with SQLite3 and OS APIs.
- Requires disciplined static analysis (`.clang-tidy`) and unit testing for all parsers.
