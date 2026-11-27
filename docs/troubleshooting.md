# KERNEX Troubleshooting Guide

## `psi_memory: [unsupported]` on Linux
- **Cause**: Kernel was compiled without `CONFIG_PSI=y` or booted without `psi=1` (common in some containers or older kernels).
- **Behavior**: KERNEX explicitly marks PSI as `unsupported` and falls back to sustained memory utilization thresholds (`KX-RULE-UTIL-*`). It never fabricates zero PSI values.

## Per-process metrics marked `permission_denied`
- **Cause**: Unprivileged user querying `/proc/<pid>/status` for processes owned by other users or protected by `hidepid`.
- **Behavior**: Inaccessible processes are marked `permission_denied` or `unavailable` without failing `kernex status`.

## `KX-RULE-STALE` in diagnosis output
- **Cause**: Latest telemetry sample age (measured via `IClock::monotonic_now_ns()`) exceeds `stale_threshold_ms`.
- **Resolution**: Run a fresh `kernex status` or verify `kernexd` sampler health via `kernex diagnose`.
