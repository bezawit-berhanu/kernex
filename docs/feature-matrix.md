# Platform Feature & Maturity Matrix

| Feature | Linux | Windows | Status |
|---|---|---|---|
| Portable core (`Result`, `IClock`, `Logger`, `Config`) | Supported | Supported | Implemented (Sprint 1) |
| SQLite metadata persistence (`schema_migrations` v1) | Supported | Supported | Implemented (Database Setup) |
| System RAM (`/proc/meminfo` / `GlobalMemoryStatusEx`) | Supported | Supported | Implemented (Sprint 2) |
| Memory Pressure (PSI `/proc/pressure/memory`) | Supported (if kernel `CONFIG_PSI=y`) | Unsupported (explicit) | Implemented (Sprint 2) |
| CPU (`/proc/stat`) & Disk I/O (`/proc/diskstats`) | Supported | Planned (Sprint 7) | Implemented on Linux (Sprint 2) |
| Per-process RSS (`/proc/<pid>/status`) | Supported (respects permissions) | Planned (Sprint 7) | Implemented on Linux (Sprint 2) |
| `kernex status` / `monitor` / `diagnose` / `logs` | Supported | Supported | Implemented (Sprint 2) |
| Versioned config v2 (`kernex config show/set/backups/rollback`) | Supported | Supported | Implemented (Sprint 3) |
| Local swap/zram/zswap detection & `kernex tiers` | Supported (read-only) | Explicit `unsupported` | Implemented (Sprint 3) |
| Systemd install/uninstall & service lifecycle | Supported (`systemd`) | Unsupported (explicit) | Implemented (Sprint 3) |
| Remote-memory server & TLS data plane | Planned (Sprint 4–5) | Disabled by policy | Planned |
