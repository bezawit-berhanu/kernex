# SRS Traceability: Inverse Requirements (Section 3.5)

| Inverse Rule | Enforcement in Sprints 1–2 | Verification |
|---|---|---|
| Never report remote capacity as physical RAM | `MemoryTierInfo::is_local` separates tiers; `remote_memory` is `disabled` | `test_tier_discovery` |
| Never fabricate zero for missing/denied metrics | `MetricValue<T>` defaults to `StatusCode::unavailable`; `parse_*` returns `parse_error`/`unavailable` | `test_metrics_defaults`, `test_linux_meminfo_parser` |
| Never log raw page data or credentials | `sanitize_log_text()` applied in `Logger::log` and `MetadataRepository::append_diagnostic_event` | `test_logging`, `test_database` |
| Never claim high usage proves a memory leak | `DiagnosisReport::disclaimer` explicitly states high usage alone does not prove a leak | `test_diagnosis` |
| Never silently alter host swap/memory settings | All Sprint 1–2 adapters and CLI commands are strictly read-only | Code inspection |
