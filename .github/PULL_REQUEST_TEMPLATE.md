## Summary
<!-- Describe the change and reference the Sprint backlog item (e.g., KX-08) and SRS IDs (e.g., FR-010). -->

## Related Issues / Backlog
- Backlog Item:
- SRS Requirements:

## Type of Change
- [ ] Foundation / Build / CI
- [ ] Portable Core
- [ ] Linux Platform Adapter
- [ ] Windows Platform Adapter
- [ ] Monitoring & Diagnostics
- [ ] Persistence / Database
- [ ] Documentation / ADR

## Definition of Done Checklist
- [ ] Code compiles cleanly with project warning flags (`-Wall -Wextra -Wpedantic -Werror` or equivalent)
- [ ] Unit tests added or updated and passing locally
- [ ] Errors, permissions, unsupported, and unavailable states are handled explicitly (no fabricated zeros)
- [ ] No secrets, raw page contents, or unrelated user data in logs or test fixtures
- [ ] Documentation and `docs/requirement-traceability.md` updated
- [ ] Does not violate KERNEX safety constraints or silently alter host memory settings
