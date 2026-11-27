# Portable Core Module (`kernex_core`)

- `error.hpp` / `error.cpp`: `StatusCode` (`ok`, `unsupported`, `unavailable`, `permission_denied`, `invalid_argument`, `stale_data`, `parse_error`, `io_error`, `not_found`, `already_exists`, `internal_error`) and `ErrorInfo`.
- `result.hpp`: `Result<T>`, `Result<void>`, and `MetricValue<T>` (prevents fabricated zeros).
- `clock.hpp` / `clock.cpp`: `IClock`, `SystemClock` (`steady_clock` + `system_clock`), and `FakeClock`.
- `logging.hpp` / `logging.cpp`: `Logger`, `RingBufferLogSink`, `StderrLogSink`, and `sanitize_log_text()`.
- `capability.hpp` / `capability.cpp`: `CapabilityReport` and `ICapabilityProvider`.
- `config.hpp` / `config.cpp`: `MonitoringConfig` with schema version and range validation.
- `metrics.hpp`, `tier.hpp`, `service_lifecycle.hpp`, `version.hpp`.
