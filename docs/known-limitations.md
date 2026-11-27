# Known Limitations (Sprints 1–2 Baseline)

- **No Transparent Remote Paging**: User-space daemons cannot intercept arbitrary process page faults. Real paging integration is gated on Sprint 7 (`KX-44`).
- **No Automated Memory Movement**: Sprints 1–2 are strictly read-only observation and diagnosis.
- **Linux-First**: PSI, `vmstat`, `loadavg`, and per-process `procfs` metrics are Linux-specific; Windows reports `GlobalMemoryStatusEx` and marks Linux-only metrics `unsupported`.
- **Single-Host Only**: Remote peer registration and synthetic page transfer begin in Sprint 4.
