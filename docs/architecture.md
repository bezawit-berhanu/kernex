# KERNEX Architecture Overview

## Module Responsibilities

| Module | Path | Responsibility |
|---|---|---|
| Portable Core | `include/kernex/core/`, `src/core/` | `StatusCode`, `Result<T>`, `MetricValue<T>`, `IClock`, `Logger`, `CapabilityReport`, `MonitoringConfig`, `TierKind`, `IServiceLifecycle` |
| SQLite Persistence | `include/kernex/db/`, `src/db/`, `db/migrations/` | Schema-versioned local metadata store for config, metric history, diagnostic events, and peer placeholders |
| Platform Adapters | `include/kernex/platform/`, `src/platform/` | `IPlatformAdapter`, `LinuxPlatformAdapter` (`procfs`), `WindowsPlatformAdapter` (`GlobalMemoryStatusEx` + explicit `unsupported` states) |
| Monitoring & Diagnostics | `include/kernex/monitor/`, `src/monitor/` | Bounded `MetricHistory`, `MonitorSampler`, `PressureClassifier`, `DiagnosisEngine`, `DiagnosticBundle` |
| CLI | `include/kernex/cli/`, `src/cli/` | `kernex` executable, argument router, text/JSON formatters, documented exit codes |
| Service Skeleton | `src/service/daemon.cpp` | Minimal `kernexd` monitoring loop with signal handling (no live paging paths) |

## Control Plane vs. Data Plane

- **Control Plane** (Sprints 1–3): Observation, capability reporting, configuration, health checks, and pressure diagnosis.
- **Data Plane** (Sprints 4–5): Bounded synthetic page buffers and authenticated TLS transport (not enabled in Sprints 1–2).
