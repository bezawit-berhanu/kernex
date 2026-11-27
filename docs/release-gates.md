# Cross-Sprint Release Gates (Sprint Backlog Section 3)

1. **Foundation Gate (Sprint 1 — Passed)**: Reproducible CMake presets, ADRs, portable core interfaces, CLI/service skeleton, and automated CI.
2. **Monitoring Gate (Sprint 2 — Passed)**: Truthful `/proc/meminfo`, PSI, CPU, disk, vmstat, loadavg, and process collection; sustained pressure classification; sanitized diagnostic export.
3. **Local Safety Gate (Sprint 3)**: Planned — zram/zswap detection, safe config backup/rollback, systemd lifecycle.
4. **Protocol Gate (Sprint 4)**: Planned — authenticated TLS remote server, quotas, synthetic page transfer.
5. **Reliability Gate (Sprint 5)**: Planned — page state machine, timeout reconciliation, failure recovery.
6. **Policy/Benchmark Gate (Sprint 6)**: Planned — deterministic cost model and comparative benchmarks.
7. **Kernel/Paging Feasibility Gate (Sprint 7)**: Planned — go/no-go review before any real OS paging integration.
