# ADR-0004: Control Plane and Data Plane Separation

- **Status**: Accepted
- **Date**: 2026-11-27
- **Backlog**: KX-02
- **SRS**: Section 2, Section 3.6

## Context
Combining policy/monitoring logic with remote page-transfer buffers risks coupling control-plane stability to network stalls or data-plane bugs.

## Decision
Strictly separate:
- **Control Plane**: Configuration, capability discovery, monitoring sampler, pressure classifier, policy engine, health checks, and structured logging.
- **Data Plane** (Sprint 4+): Bounded synthetic page buffers, length-framed TLS transport, session isolation, and integrity verification.

## Consequences
- Monitoring and diagnosis (Sprint 2) operate independently of any remote peer or data plane.
- Synthetic page testing can validate the data plane before any real paging integration.
