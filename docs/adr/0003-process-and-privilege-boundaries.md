# ADR-0003: Process and Privilege Boundaries

- **Status**: Accepted
- **Date**: 2026-11-27
- **Backlog**: KX-02
- **SRS**: Section 2.1, Section 2.3, NFR-SEC-002

## Context
KERNEX includes a CLI (`kernex`), a local background service (`kernexd`), and a future remote-memory server. Monitoring `/proc/meminfo` and `/proc/pressure/memory` generally works unprivileged, whereas inspecting arbitrary `/proc/<pid>/` or managing `systemd` services requires elevated privileges.

## Decision
1. Separate the unprivileged `kernex` CLI from the local service `kernexd`.
2. Read-only commands (`status`, `monitor`, `diagnose`) never escalate privileges and mark inaccessible per-process metrics as `permission_denied` or `unavailable`.
3. Privileged operations (future `install`, `start`, `stop`, `zram` changes) must be explicit and auditable.

## Consequences
- Normal users can inspect system status safely without `root`.
- Principle of least privilege is enforced from Sprint 1.
