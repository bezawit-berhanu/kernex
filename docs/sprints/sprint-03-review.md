# Sprint 3 Review & Retrospective — Local Memory Tiers, Configuration & Safe Service Lifecycle

## Sprint Goal
Detect and describe existing local memory mechanisms, manage KERNEX configuration safely, and provide install/service lifecycle operations with rollback.

## Completed Backlog Items
- **KX-15**: Versioned `MonitoringConfig` v2 with budgets, feature flags, retention limits, and `kernex config show/set` validation.
- **KX-16**: SQLite schema v2 migration (`0002_sprint3_config_benchmarks_backups.sql`), `BenchmarkRecord`, and `ConfigBackupRecord` transactional persistence.
- **KX-17**: Read-only Linux detection for `/proc/swaps`, `/sys/block/zram*`, and `/sys/module/zswap/parameters/*`.
- **KX-18**: 4-tier inventory (`physical_ram`, `local_compressed`, `local_swap`, `remote_memory`) and `kernex tiers [--json]`.
- **KX-19**: Pre-change backup snapshots, planned change display, `--yes` confirmation gating, and `kernex config backups/rollback`.
- **KX-20**: `SystemdServiceManager` with hardened systemd unit generation, `install`/`uninstall`, `start`/`stop`/`restart`/`status`.
- **KX-21**: Preflight checks (OS/systemd, privilege, binary presence, config validation), partial-install rollback, and `kernexd` startup config guard.
