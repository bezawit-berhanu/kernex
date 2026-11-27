# Windows Platform Adapter (`kernex_platform`)

Provides cross-platform compilation and truthful capability reporting on Windows (`KX-04`, `KX-46`):
- Uses `GlobalMemoryStatusEx` (`<windows.h>`) to report physical RAM total, available, used, and utilization.
- Explicitly marks Linux-only interfaces (`psi_memory`, `vmstat`, `loadavg`) as `unsupported`.
- Explicitly marks `remote_memory` as `disabled` per SRS Section 3.1.3 and Section 4.
