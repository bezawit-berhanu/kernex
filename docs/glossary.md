# KERNEX Glossary

- **Control Plane**: Configuration, capability discovery, monitoring, pressure classification, and health checks.
- **Data Plane**: Transfer and integrity verification of synthetic (or future supported) page objects.
- **PSI (Pressure Stall Information)**: Linux kernel interface (`/proc/pressure/memory`) reporting `some` and `full` stall percentages.
- **Sustained Evidence**: Requiring multiple consecutive samples (`sustained_window_samples`) before escalating pressure state, avoiding reaction to transient spikes.
- **Truthful Metric**: A metric wrapped in `MetricValue<T>` that preserves `StatusCode` (`unavailable`, `unsupported`, `permission_denied`, `parse_error`, `stale_data`) rather than fabricating `0`.
