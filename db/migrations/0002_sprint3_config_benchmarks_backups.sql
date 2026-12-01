-- KERNEX SQLite Metadata Schema v2 (Sprint 3: KX-15, KX-16, KX-19)
-- Adds resource limits, feature flags, retention settings, benchmark_records, and config_backups.

ALTER TABLE configuration ADD COLUMN max_local_memory_budget_mb INTEGER NOT NULL DEFAULT 512;
ALTER TABLE configuration ADD COLUMN max_remote_memory_budget_mb INTEGER NOT NULL DEFAULT 0;
ALTER TABLE configuration ADD COLUMN retention_metric_rows INTEGER NOT NULL DEFAULT 1000;
ALTER TABLE configuration ADD COLUMN retention_event_rows INTEGER NOT NULL DEFAULT 1000;
ALTER TABLE configuration ADD COLUMN enable_local_compression INTEGER NOT NULL DEFAULT 0;
ALTER TABLE configuration ADD COLUMN enable_remote_memory INTEGER NOT NULL DEFAULT 0;
ALTER TABLE configuration ADD COLUMN enable_diagnostics_export INTEGER NOT NULL DEFAULT 1;
UPDATE configuration SET schema_version = 2 WHERE schema_version < 2;

CREATE TABLE IF NOT EXISTS benchmark_records (
    run_id TEXT PRIMARY KEY,
    workload_id TEXT NOT NULL,
    environment_json TEXT NOT NULL,
    config_json TEXT NOT NULL,
    median_latency_us REAL,
    throughput_mb_s REAL,
    status TEXT NOT NULL,
    created_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS config_backups (
    backup_id TEXT PRIMARY KEY,
    schema_version INTEGER NOT NULL,
    config_json TEXT NOT NULL,
    reason TEXT NOT NULL,
    created_at TEXT NOT NULL
);
