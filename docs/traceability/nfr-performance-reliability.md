# SRS Traceability: Non-Functional Performance & Reliability

| NFR ID | Target | Implementation | Verification |
|---|---|---|---|
| NFR-PERF-001 | Low idle CPU overhead | On-demand CLI + configurable `sampling_interval_ms` (default 2000 ms) | `test_config` |
| NFR-PERF-002 | Bounded memory use | `MetricHistory(capacity)`, `RingBufferLogSink(max_records)`, SQLite row pruning | `test_history_ring_buffer`, `test_history_concurrency`, `test_database` |
| NFR-PERF-003 | Configurable sampling | `MonitoringConfig::sampling_interval_ms`, `kernex monitor --interval` | `test_cli_monitor_and_logs` |
| NFR-REL-004 | Fail safe on invalid config | `MonitoringConfig::validate()` rejects invalid thresholds/intervals | `test_config`, `test_config_json` |
