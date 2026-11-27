-- KERNEX SQLite Metadata Schema v1
-- SRS Section 3.7: Logical Database Requirements
-- IMPORTANT: Raw memory page contents and secret credentials MUST NEVER be stored here.

PRAGMA foreign_keys = ON;
PRAGMA journal_mode = WAL;

CREATE TABLE IF NOT EXISTS schema_migrations (
    version INTEGER PRIMARY KEY,
    name TEXT NOT NULL,
    applied_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS configuration (
    id INTEGER PRIMARY KEY CHECK (id = 1),
    schema_version INTEGER NOT NULL,
    sampling_interval_ms INTEGER NOT NULL,
    history_capacity INTEGER NOT NULL,
    stale_threshold_ms INTEGER NOT NULL,
    psi_elevated_some_avg10 REAL NOT NULL,
    psi_high_some_avg10 REAL NOT NULL,
    psi_critical_full_avg10 REAL NOT NULL,
    util_elevated_pct REAL NOT NULL,
    util_high_pct REAL NOT NULL,
    util_critical_pct REAL NOT NULL,
    sustained_window_samples INTEGER NOT NULL,
    policy_profile TEXT NOT NULL,
    updated_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS peers (
    peer_id TEXT PRIMARY KEY,
    endpoint TEXT NOT NULL,
    protocol_version TEXT NOT NULL,
    trust_status TEXT NOT NULL,
    quota_bytes INTEGER NOT NULL DEFAULT 0,
    last_health_check_at TEXT,
    enabled INTEGER NOT NULL DEFAULT 0,
    created_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS metric_history (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    wall_timestamp TEXT NOT NULL,
    monotonic_ns INTEGER NOT NULL,
    sampling_interval_ms INTEGER NOT NULL,
    source TEXT NOT NULL,
    mem_total_bytes INTEGER,
    mem_available_bytes INTEGER,
    mem_utilization_pct REAL,
    psi_some_avg10 REAL,
    psi_full_avg10 REAL,
    cpu_utilization_pct REAL,
    pressure_state TEXT NOT NULL,
    valid INTEGER NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_metric_history_mono ON metric_history(monotonic_ns DESC);

CREATE TABLE IF NOT EXISTS diagnostic_events (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    wall_timestamp TEXT NOT NULL,
    severity TEXT NOT NULL,
    component TEXT NOT NULL,
    event_id TEXT NOT NULL,
    message TEXT NOT NULL,
    sanitized_context TEXT
);

CREATE INDEX IF NOT EXISTS idx_diagnostic_events_ts ON diagnostic_events(wall_timestamp DESC);
