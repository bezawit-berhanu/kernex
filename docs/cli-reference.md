# KERNEX CLI Reference

## Exit Codes
- `0`: Success
- `2`: Invalid arguments or unknown command
- `3`: Permission denied
- `4`: Service unavailable
- `5`: Unsupported platform or planned-but-unimplemented command
- `10`: Internal error

## Implemented Commands

### `kernex help` / `--help` / `-h`
Displays command syntax, platform availability, and exit codes.

### `kernex version` / `--version` / `-v` [--json]
Prints build version, git commit, target OS/arch, compiler, SRS baseline, and protocol version.

### `kernex status` [--json]
Queries the platform adapter (read-only) and reports physical RAM, PSI pressure (Linux), CPU/disk indicators, local tiers, and explainable pressure diagnosis.

### `kernex monitor` [--samples N] [--interval MS] [--json]
Runs `N` sampling cycles at `MS` millisecond intervals using monotonic timing.

### `kernex diagnose` [--export PATH] [--json]
Evaluates component health (`core`, `platform_adapter`, `sampler`, `database`) and optionally exports a sanitized JSON diagnostic bundle.

### `kernex logs` [--limit N] [--json]
Displays recent structured log records with credentials redacted.
