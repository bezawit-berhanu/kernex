# SRS Traceability: Security, Maintainability & Portability

| NFR ID | Requirement | Implementation | Verification |
|---|---|---|---|
| NFR-SEC-002 | Least privilege | Read-only `procfs` queries; `EACCES` mapped to `permission_denied` | `test_linux_adapter_fixtures` |
| NFR-SEC-004 | No secrets in logs | `sanitize_log_text()` redacts tokens, passwords, keys, page payloads | `test_logging`, `test_log_redaction_patterns` |
| NFR-MNT-001 | Portable core separation | `include/kernex/core/` and `monitor/` free of OS headers | `scripts/check-includes.py` |
| NFR-MNT-003 | Automated unit tests | 30+ CTest targets + CI matrix | `.github/workflows/ci.yml` |
| NFR-MNT-004 | Reproducible builds | `CMakePresets.json`, `docs/dependencies.md` | CMake presets |
| NFR-PORT-001 | Compiles on Linux & Windows | `LinuxPlatformAdapter` + `WindowsPlatformAdapter` | CI `ubuntu-latest` & `windows-latest` |
