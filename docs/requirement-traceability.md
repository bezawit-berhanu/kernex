# Requirement Traceability Matrix (Sprints 1–2)

| Backlog ID | SRS IDs | Implementation | Verification |
|---|---|---|---|
| KX-01 | Project Foundation | Repo layout, `.github/ISSUE_TEMPLATE/`, `PULL_REQUEST_TEMPLATE.md`, `CONTRIBUTING.md` | Clean clone + CI |
| KX-02 | Section 3.6 | `docs/adr/0001` through `0008` | ADR review |
| KX-03 | NFR-MNT-004 | `CMakeLists.txt`, `CMakePresets.json`, `cmake/*.cmake`, `docs/dependencies.md` | CMake configure + build |
| KX-04 | NFR-MNT-001, NFR-MNT-002, NFR-PORT-001 | `include/kernex/core/*.hpp`, `include/kernex/platform/adapter.hpp` | `test_result_and_error`, `test_capability`, `test_clock` |
| KX-05 | FR-007, Section 3.1.1 | `src/cli/router.cpp`, `cmd_help_version.cpp`, `cmd_placeholders.cpp` | `test_cli_router` |
| KX-06 | NFR-MNT-003 | `.github/workflows/ci.yml`, `tests/test_framework.hpp`, `tests/smoke/cli_smoke_test.cpp` | CTest + CI |
| KX-07 | Section 3.8 | `README.md`, `docs/development-setup.md`, `docs/architecture.md`, `docs/feature-matrix.md` | Doc review |
| KX-08 | FR-010, FR-015 | `parse_proc_meminfo` in `src/platform/linux_proc_parser.cpp` | `test_linux_meminfo_parser` |
| KX-09 | FR-013, FR-015 | `parse_proc_psi_memory` in `src/platform/linux_proc_parser.cpp` | `test_linux_psi_parser` |
| KX-10 | FR-011, FR-012 | `parse_proc_stat_cpu`, `parse_proc_diskstats`, `parse_proc_pid_status` | `test_linux_proc_io_cpu_parser` |
| KX-11 | FR-014, FR-016, NFR-PERF-002 | `MetricHistory`, `MonitorSampler` | `test_history_ring_buffer`, `test_sampler` |
| KX-12 | FR-007, Section 3.1.1 | `cmd_status.cpp`, `cmd_monitor.cpp`, `formatter.cpp` | `cli_smoke_test` |
| KX-13 | FR-017 to FR-021 | `PressureClassifier`, `DiagnosisEngine` | `test_pressure_classifier`, `test_diagnosis` |
| KX-14 | FR-022, NFR-MNT-005, NFR-SEC-004 | `Logger`, `RingBufferLogSink`, `DiagnosticBundle`, `cmd_diagnose.cpp`, `cmd_logs.cpp` | `test_logging`, `test_diagnostics_bundle` |
| KX-16 (DB) | Section 3.7 | `Database`, `migrations.cpp` (v1 & v2), `MetadataRepository`, `scripts/init-db.py` | `test_database`, `test_db_v2_migration` |
| KX-15 | Section 3.7, NFR-REL-004 | `MonitoringConfig` v2, `cmd_config.cpp` | `test_config_set_get` |
| KX-17 | FR-030, FR-031, FR-033 | `parse_proc_swaps`, `parse_zram_sysfs`, `parse_zswap_params` | `test_linux_swaps_zram_zswap` |
| KX-18 | FR-032, FR-033 | `discover_tiers()`, `cmd_tiers.cpp` | `test_cli_tiers` |
| KX-19 | FR-031, FR-034 | `backup.hpp`, `cmd_config.cpp` (`backups`, `rollback`) | `test_config_backup_and_cli` |
| KX-20 | FR-001, FR-003, FR-005, FR-006 | `SystemdServiceManager`, `cmd_lifecycle.cpp` | `test_systemd_lifecycle` |
| KX-21 | FR-002, NFR-SEC-002 | `preflight_install()`, partial rollback, `daemon.cpp` guard | `test_systemd_lifecycle` |
