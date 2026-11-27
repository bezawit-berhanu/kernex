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
| Local swap/zram/zswap & systemd lifecycle | Planned (Sprint 3) | Planned (Sprint 7) | Planned |
| Remote-memory server & TLS data plane | Planned (Sprint 4–5) | Disabled by policy | Planned |
