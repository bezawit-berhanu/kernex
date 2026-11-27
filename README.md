# KERNEX — Kernel-aware Networked Memory Extension System

> **Status**: Research Prototype (Sprints 1–2: Foundation, Architecture, Linux Monitoring & Diagnostics)
> **SRS Baseline**: v1.0 (04 November 2026)

KERNEX is a Linux-first systems-engineering research prototype for observing memory pressure, coordinating local memory tiers, and evaluating controlled, authenticated remote-memory experiments on a trusted local network.

## Important Scope & Safety Notice

- KERNEX **does not** replace physical RAM or make network memory equivalent in latency to local DRAM.
- A user-space daemon **cannot** transparently intercept arbitrary process page faults; real paging integration is a separate feasibility gate (Sprint 7), not an assumed outcome.
- In Sprints 1–2, **no automated memory movement is enabled**. All monitoring and diagnostic commands are strictly read-only.

## Feature Maturity Matrix

| Capability | Status | Platform | Notes |
|---|---|---|---|
| Portable core interfaces & capability model | Implemented | Linux / Windows | `KX-04` |
| `kernex` CLI skeleton (`help`, `version`, subcommands) | Implemented | Linux / Windows | `KX-05` |
| SQLite metadata persistence (schema v1) | Implemented | Linux / Windows | `KX-16` foundation |
| Linux `/proc/meminfo` memory metrics | Implemented | Linux (fixture-tested cross-platform) | `KX-08` |
| Linux PSI (`/proc/pressure/memory`) metrics | Implemented | Linux (fixture-tested cross-platform) | `KX-09` |
| Process, CPU (`/proc/stat`) & disk I/O (`/proc/diskstats`) | Implemented | Linux (fixture-tested cross-platform) | `KX-10` |
| Bounded monitoring sampler & ring-buffer history | Implemented | Linux / Windows | `KX-11` |
| `kernex status` & `kernex monitor` (text + JSON) | Implemented | Linux / Windows | `KX-12` |
| Pressure classification & explainable diagnosis | Implemented | Linux / Windows | `KX-13` |
| Structured logging, health checks & diagnostic bundle | Implemented | Linux / Windows | `KX-14` |
| Local swap/zram/zswap inventory & systemd lifecycle | Planned (Sprint 3) | Linux | `KX-15`–`KX-21` |
| Remote-memory server, TLS protocol & synthetic pages | Planned (Sprint 4–5) | Linux | `KX-22`–`KX-35` |
| Policy engine & comparative benchmarks | Planned (Sprint 6) | Linux | `KX-36`–`KX-42` |
| Paging feasibility gate & Windows monitoring parity | Planned (Sprint 7) | Linux / Windows | `KX-43`–`KX-49` |

## Quick Start

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug --output-on-failure
./build/linux-debug/kernex --help
```

On Windows (MinGW-w64 / Ninja):

```powershell
cmake --preset windows-debug
cmake --build --preset windows-debug
ctest --preset windows-debug --output-on-failure
.\build\windows-debug\kernex.exe --help
```

See [docs/development-setup.md](docs/development-setup.md) for full prerequisites and build instructions.
