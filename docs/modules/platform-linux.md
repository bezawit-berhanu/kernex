# Linux Platform Adapter (`kernex_platform`)

Reads host telemetry strictly read-only from `procfs` (`proc_root`, defaulting to `/proc`):
- `/proc/meminfo` -> `SystemMemoryMetrics` (kB -> bytes, `used = total - available`, `Dirty`, `Writeback`, `AnonPages`, `Shmem`, `SwapTotal`, `SwapFree`)
- `/proc/pressure/memory` -> `PsiResourceMetrics` (`some`/`full` `avg10`/`avg60`/`avg300`/`total`)
- `/proc/stat` -> `RawCpuTimes` & `compute_cpu_delta`
- `/proc/diskstats` -> `DiskIoMetrics` (filtering `loop*` and `ram*`)
- `/proc/vmstat` -> `VmstatMetrics` (`pswpin`, `pswpout`, `pgfault`, `pgmajfault`)
- `/proc/loadavg` -> `LoadAvgMetrics`
- `/proc/<pid>/status` -> `ProcessMemoryInfo` (marks `EACCES`/`EPERM` as `permission_denied`)
