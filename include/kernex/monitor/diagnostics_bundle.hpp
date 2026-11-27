#pragma once

#include "kernex/core/capability.hpp"
#include "kernex/core/config.hpp"
#include "kernex/core/logging.hpp"
#include "kernex/core/metrics.hpp"
#include "kernex/core/result.hpp"

#include <optional>
#include <string>
#include <vector>

namespace kernex::monitor {

enum class HealthStatus {
    healthy = 0,
    degraded,
    unhealthy
};

[[nodiscard]] constexpr std::string_view to_string(HealthStatus s) noexcept {
    switch (s) {
        case HealthStatus::healthy:
            return "healthy";
        case HealthStatus::degraded:
            return "degraded";
        case HealthStatus::unhealthy:
            return "unhealthy";
    }
    return "unhealthy";
}

struct ComponentHealth {
    std::string component;
    HealthStatus status{HealthStatus::healthy};
    std::string detail;
};

struct DiagnosticBundle {
    std::string generated_at_iso8601;
    std::string kernex_version;
    core::CapabilityReport capabilities;
    core::MonitoringConfig config;
    std::vector<ComponentHealth> health_checks;
    std::optional<core::TelemetrySnapshot> latest_snapshot;
    std::vector<core::LogRecord> sanitized_logs;

    [[nodiscard]] std::string to_json() const;
    [[nodiscard]] core::Result<void> write_to_file(const std::string& path) const;
};

[[nodiscard]] std::vector<ComponentHealth> evaluate_component_health(
    const core::CapabilityReport& caps,
    const std::optional<core::TelemetrySnapshot>& latest_snap,
    bool db_ok);

}  // namespace kernex::monitor
