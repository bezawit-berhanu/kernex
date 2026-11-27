# ADR-0008: Unresolved Feasibility Questions (Deferred to Gate Reviews)

- **Status**: Open / Tracking
- **Date**: 2026-11-27
- **Backlog**: KX-02, KX-44
- **SRS**: Appendix A.9 (Open Questions), Section 3.2.4 (Feasibility Boundary)

## Context
A user-space daemon cannot transparently intercept arbitrary process page faults. Several architectural questions must remain explicitly open until empirical data and feasibility reviews are completed.

## Tracked Unresolved Questions
1. **Q1 (Linux Kernel Paging Path)**: Will a future paging experiment use a controlled NBD/swap-backed block device, `userfaultfd` for opt-in workloads, or a dedicated kernel module? (Gate: Sprint 7 `KX-44`).
2. **Q2 (Remote Crash Durability)**: If the remote peer crashes after acknowledging a page write, can the system guarantee page recovery without retaining a local compressed/swap copy?
3. **Q3 (Acceptable LAN Latency/Bandwidth)**: What RTT and throughput floor is required before remote tiering outperforms local SSD swap? (Gate: Sprint 6 `KX-41`).
4. **Q4 (Windows Kernel Integration)**: Which WDK model would be required for future Windows paging, and is it warranted? (Gate: Sprint 7 `KX-46`).

## Decision
Record these as non-committed feasibility gates. Do not implement custom kernel hooks or claim transparent paging in Sprints 1–6.
