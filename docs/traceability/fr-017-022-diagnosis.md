# SRS Traceability: Pressure Diagnosis & Observability (FR-017 to FR-022)

| SRS ID | Priority | Status | Implementation | Verification |
|---|---|---|---|---|
| FR-017 | High | Implemented | `PressureClassifier::classify` (`normal`, `elevated`, `high`, `critical`, `unknown`) | `test_pressure_classifier` |
| FR-018 | High | Implemented | `sustained_window_samples` hold (`KX-RULE-TRANSIENT-HOLD`) | `test_pressure_classifier` |
| FR-019 | High | Implemented | `DiagnosisEngine::diagnose` candidate processes + explicit non-leak disclaimer | `test_diagnosis` |
| FR-020 | Medium | Implemented | `DiagnosisEngine` correlates `cpu_iowait_pct` and `vmstat.pgmajfault` | `test_diagnosis_correlation`, `test_high_pressure_fixtures` |
| FR-021 | High | Implemented | `PressureClassification::rule_id`, `window_ms`, `rationale`, `recommendation` | `test_diagnosis_states` |
| FR-022 | Medium | Implemented | `DiagnosticBundle` + `kernex diagnose --export` | `test_diagnostics_bundle`, `test_cli_diagnose_export` |
