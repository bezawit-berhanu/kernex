# Third-Party Dependencies

All third-party dependencies are pinned by exact version and audited for license compatibility (KX-03, SRS Section 2.4).

| Dependency | Version | License | Location | Purpose |
|---|---|---|---|---|
| SQLite3 Amalgamation | 3.47.2 (3470200) | Public Domain | `third_party/sqlite/` | Local metadata persistence (`kernex_db`) |
| C++20 Standard Library | ISO/IEC 14882:2020 | Toolchain-provided | System | Core containers, `chrono`, `filesystem`, `string_view` |
| CMake | >= 3.21 | BSD-3-Clause | Build tool | Cross-platform build configuration |
| Ninja | >= 1.11 | Apache-2.0 | Build tool | Fast incremental builds |
