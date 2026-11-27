# Contributing to KERNEX

Thank you for contributing to **KERNEX** (*Kernel-aware Networked Memory Extension System*).

## Engineering Principles & Safety Rules

1. **Truthful Metrics**: Never fabricate `0` values for missing, stale, malformed, or permission-denied metrics. Always return explicit `unavailable`, `unsupported`, or `permission_denied` states.
2. **Safety First**: Never silently alter host memory, swap, zram, zswap, or sysctl settings.
3. **No Sensitive Data in Logs**: Never log raw page contents, credentials, private keys, or unrelated user files.
4. **Portable Core**: Keep Linux-specific and Windows-specific types (`procfs`, `sysfs`, Win32 handles) isolated behind `include/kernex/platform/` adapters.

## Branch & Commit Conventions

- **Main branch**: `main` (always buildable and passing tests)
- **Feature branches** (for PRs): `feat/<kx-id>-<short-slug>`, `fix/<kx-id>-<short-slug>`, `docs/<short-slug>`
- **Commit messages** (Conventional Commits):
  - `feat(scope): description (KX-XX)`
  - `fix(scope): description (KX-XX)`
  - `docs(adr): description (KX-02)`
  - `test(scope): description (KX-XX)`
  - `chore(build): description (KX-03)`

## Pull Request Checklist

Every PR must pass the CI pipeline (Linux + Windows build, unit tests, smoke tests, formatting check) and satisfy the Definition of Done in `.github/PULL_REQUEST_TEMPLATE.md`.
