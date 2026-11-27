# ADR-0005: IPC and CLI-to-Service Boundary

- **Status**: Accepted
- **Date**: 2026-11-27
- **Backlog**: KX-02, KX-12
- **SRS**: Section 3.1.1, FR-005, FR-007

## Context
`kernex status` and `kernex monitor` must work both when the background service (`kernexd`) is active and when it is inactive (degraded/direct-adapter fallback).

## Decision
- On Linux, `kernexd` exposes a local Unix domain socket (for control-plane queries, Sprint 3+).
- When `kernexd` is inactive, `kernex status` and `kernex monitor` fall back cleanly to direct read-only platform adapter queries and explicitly report `service: inactive`.

## Consequences
- Users can diagnose host memory pressure even if `kernexd` is stopped or not yet installed.
