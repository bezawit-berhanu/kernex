# Monitoring & Diagnostics Module (`kernex_monitor`)

- `MetricHistory`: Thread-safe bounded ring buffer with monotonic staleness detection (`is_latest_stale`).
- `MonitorSampler`: Collects `TelemetrySnapshot` from `IPlatformAdapter`, stamps with `IClock`, and logs structured events.
- `PressureClassifier`: Deterministic `normal`/`elevated`/`high`/`critical`/`unknown` classification requiring sustained evidence (`sustained_window_samples`).
- `DiagnosisEngine`: Generates `DiagnosisReport` with `rule_id`, observed values, correlated iowait/major-fault notes, recommendation, and explicit non-leak disclaimer.
- `DiagnosticBundle`: Evaluates component health (`core`, `platform_adapter`, `sampler`, `database`) and exports sanitized JSON bundles.
