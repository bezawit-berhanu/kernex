# ADR-0007: Linux-First Scope and Windows Readiness Strategy

- **Status**: Accepted
- **Date**: 2026-11-27
- **Backlog**: KX-02, KX-46
- **SRS**: Section 1.1, Section 3.1.3, NFR-PORT-001..005

## Context
Linux provides transparent, documented user-space interfaces (`/proc/meminfo`, `/proc/pressure/memory`, `/proc/stat`, `/proc/diskstats`, `/sys/block/zram*`). Windows has different APIs (`GlobalMemoryStatusEx`, Performance Counters) and no user-space PSI equivalent.

## Decision
- Implement full monitoring, pressure diagnosis, and future remote-memory experiments on **Linux first**.
- Maintain a **portable core** (`kernex_core`, `kernex_monitor`, `kernex_db`, `kernex_cli`) that compiles and passes unit tests on both Linux and Windows.
- Provide a `WindowsPlatformAdapter` that reports documented Windows memory status where available or explicit `unsupported` states for Linux-only features (PSI, zram, zswap).

## Consequences
- Portable core never leaks Linux-specific structs or file descriptors.
- Windows readiness is verified continuously in CI without overclaiming feature parity.
