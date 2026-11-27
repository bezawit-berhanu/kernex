# SRS Traceability: Installation & Lifecycle (FR-001 to FR-007)

| SRS ID | Priority | Status (Sprints 1–2) | Implementation / Artifact | Verification |
|---|---|---|---|---|
| FR-001 | Critical | Foundation Ready | `docs/development-setup.md`, `CMakeLists.txt` | Clean build via presets |
| FR-002 | Critical | Foundation Ready | `CapabilityReport`, `LinuxPlatformAdapter`, `WindowsPlatformAdapter` | `test_linux_adapter_fixtures`, `test_windows_adapter` |
| FR-003 | High | Planned (Sprint 3) | `CapabilityReport::service_manager` detects `systemd` | `test_capability` |
| FR-004 | High | Planned (Sprint 7) | `WindowsPlatformAdapter` reports `windows-scm-planned` | `test_windows_adapter` |
| FR-005 | Critical | Skeleton Ready | `IServiceLifecycle`, `src/service/daemon.cpp`, `ServiceHealthTracker` | `test_service_health` |
| FR-006 | High | Planned (Sprint 3) | `cmd_placeholders.cpp` (`uninstall`) | `test_router_all_placeholders` |
| FR-007 | High | Implemented | `kernex help`, `version`, `status`, `diagnose`, `logs` (`--json`) | `test_cli_router`, `cli_smoke_test` |
