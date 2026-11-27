# CLI Module (`kernex_cli_lib`)

- `exit_codes.hpp`: Documented non-zero exit codes (`2`=invalid args, `3`=permission denied, `4`=service unavailable, `5`=unsupported/planned, `10`=internal error).
- `router.cpp`: Dispatches `help`, `version`, `status`, `monitor`, `diagnose`, `logs`, and Sprint 3–6 placeholders.
- `formatter.cpp`: Human-readable text and stable JSON output, explicitly labeling `[unsupported]` / `[unavailable]` metrics.
