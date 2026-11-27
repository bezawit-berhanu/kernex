# Security and Safety Constraints

1. **No Silent Host Modification**: Sprints 1–2 perform strictly read-only monitoring.
2. **Truthful State Reporting**: Missing, malformed, stale, or permission-denied metrics return explicit `StatusCode` states (`unavailable`, `unsupported`, `permission_denied`, `stale_data`), never fabricated zeros.
3. **Credential & Payload Redaction**: `sanitize_log_text()` redacts `password=`, `token=`, `secret=`, `private_key=`, `api_key=`, and `page_payload=` before writing to log sinks or SQLite `diagnostic_events`.
4. **Database Hygiene**: SQLite (`kernex.db`) stores only metadata (configuration, peer placeholders, metric history summaries, sanitized events) and sets `0600` permissions on POSIX.
5. **Non-Leak Disclaimer**: `DiagnosisEngine` explicitly notes that high memory utilization alone does not prove a memory leak.
