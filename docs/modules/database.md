# Database Module (`kernex_db`)

- `Database`: RAII SQLite3 wrapper with WAL mode, foreign keys, busy timeout, `0600` POSIX permissions, and `in_transaction()` rollback safety.
- `migrations.cpp`: Idempotent `schema_migrations` tracking (`0001_initial_schema`).
- `MetadataRepository`: Transactional CRUD for `configuration`, `peers` (placeholders only), `metric_history` (bounded retention), and `diagnostic_events` (sanitized).
