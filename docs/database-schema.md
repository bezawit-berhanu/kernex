# KERNEX Local Metadata Database Schema (v1)

The local SQLite database (`kernex.db`) stores operational metadata only. Per SRS Section 3.7, raw memory page payloads and secret credentials are **never** stored in this database.

## Tables

1. `schema_migrations`
   - `version` (INTEGER PRIMARY KEY), `name` (TEXT), `applied_at` (TEXT ISO-8601 UTC)
2. `configuration`
   - Singleton row (`id = 1`) storing `sampling_interval_ms`, `history_capacity`, `stale_threshold_ms`, PSI/utilization thresholds, `sustained_window_samples`, `policy_profile`, and `updated_at`.
3. `peers`
   - Registered peer metadata placeholders (`peer_id`, `endpoint`, `protocol_version`, `trust_status`, `quota_bytes`, `last_health_check_at`, `enabled`, `created_at`). No plaintext secrets.
4. `metric_history`
   - Bounded rolling history of telemetry summaries (`wall_timestamp`, `monotonic_ns`, `sampling_interval_ms`, `source`, `mem_total_bytes`, `mem_available_bytes`, `mem_utilization_pct`, `psi_some_avg10`, `psi_full_avg10`, `cpu_utilization_pct`, `pressure_state`, `valid`).
5. `diagnostic_events`
   - Sanitized structured log events (`wall_timestamp`, `severity`, `component`, `event_id`, `message`, `sanitized_context`).

## Initialization

```bash
python scripts/init-db.py --db kernex.db
```
