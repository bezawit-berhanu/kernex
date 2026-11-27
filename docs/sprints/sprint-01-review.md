# Sprint 1 Review & Retrospective — Project Foundation, Architecture & Development Environment

## Sprint Goal
Establish a reproducible Linux-first development environment, define the architecture, and deliver a minimal KERNEX executable/service skeleton without touching live paging paths.

## Completed Backlog Items
- **KX-01**: Repository layout (`include/kernex/`, `src/`, `db/`, `tests/`, `docs/`, `scripts/`), issue/PR templates, labels, `CONTRIBUTING.md`.
- **KX-02**: Architecture Decision Records `ADR-0001` through `ADR-0008` covering C++20, CMake, process/privilege boundaries, control/data plane separation, IPC, SQLite, Linux-first/Windows readiness, and open feasibility gates.
- **KX-03**: CMake + Ninja + `CMakePresets.json` (`linux-debug`, `linux-release`, `windows-debug`, `windows-release`), strict warnings, pinned SQLite 3.47.2 amalgamation.
- **KX-04**: Portable core interfaces (`StatusCode`, `Result<T>`, `MetricValue<T>`, `IClock`, `Logger`, `CapabilityReport`, `IMemoryMetricsProvider`, `ITierDiscovery`, `IServiceLifecycle`).
- **KX-05**: `kernex` CLI skeleton with `help`, `version`, documented exit codes, and planned command placeholders; minimal `kernexd` service skeleton.
- **KX-06**: Deterministic C++20 unit test harness, CTest integration, smoke tests, and GitHub Actions CI for Linux & Windows.
- **KX-07**: Baseline documentation (`README.md`, `docs/development-setup.md`, `docs/architecture.md`, `docs/coding-standards.md`, `docs/feature-matrix.md`).
