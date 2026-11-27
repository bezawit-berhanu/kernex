# ADR-0006: Local Metadata Persistence (SQLite)

- **Status**: Accepted
- **Date**: 2026-11-27
- **Backlog**: KX-02, KX-16
- **SRS**: Section 3.7 (Logical Database Requirements)

## Context
KERNEX needs durable, transactional, schema-versioned storage for configuration, peer metadata placeholders, bounded metric history metadata, and diagnostic/audit events — without storing raw memory page contents or secrets.

## Decision
Use **SQLite 3** (amalgamation pinned in `third_party/sqlite/`) with:
- Explicit `schema_migrations` version table.
- Transactional updates and bounded retention pruning.
- Restrictive file permissions (`0600` on POSIX).
- Strict prohibition on storing raw page payloads or plaintext credentials.

## Consequences
- Zero external database server dependency.
- Transactional integrity and easy inspection via standard SQLite tooling.
