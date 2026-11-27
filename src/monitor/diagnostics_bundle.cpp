#include "kernex/monitor/diagnostics_bundle.hpp"

#include <fstream>
#include <sstream>

namespace kernex::monitor {

namespace {

std::string json_escape(std::string_view input) {
    std::string out;
    out.reserve(input.size() + 8);
    for (const char ch : input) {
        switch (ch) {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                out += ch;
                break;
        }
    }
    return out;
}

}  // namespace

std::vector<ComponentHealth> evaluate_component_health(
    const core::CapabilityReport& caps,
    const std::optional<core::TelemetrySnapshot>& latest_snap,
    bool db_ok) {
    std::vector<ComponentHealth> checks;
    checks.push_back(ComponentHealth{"core", HealthStatus::healthy, "Portable core initialized"});

    const auto mem_cap = caps.find("proc_meminfo");
    const auto win_cap = caps.find("global_memory_status");
    const bool adapter_ok =
        (mem_cap && mem_cap->state == core::CapabilityState::supported) ||
        (win_cap && win_cap->state == core::CapabilityState::supported);

    checks.push_back(ComponentHealth{
        "platform_adapter",
        adapter_ok ? HealthStatus::healthy : HealthStatus::degraded,
        adapter_ok ? "Host memory interface supported" : "Host memory interface unavailable",
    });

    checks.push_back(ComponentHealth{
        "sampler",
        (latest_snap && latest_snap->valid) ? HealthStatus::healthy : HealthStatus::degraded,
        (latest_snap && latest_snap->valid) ? "Valid telemetry collected"
                                            : "No valid telemetry snapshot yet",
    });

    checks.push_back(ComponentHealth{
        "database",
        db_ok ? HealthStatus::healthy : HealthStatus::degraded,
        db_ok ? "SQLite metadata store ready" : "SQLite metadata store not attached",
    });

    return checks;
}

std::string DiagnosticBundle::to_json() const {
    std::ostringstream oss;
    oss << "{\"generated_at\":\"" << json_escape(generated_at_iso8601)
        << "\",\"kernex_version\":\"" << json_escape(kernex_version)
        << "\",\"capabilities\":" << capabilities.to_json()
        << ",\"config\":" << config.to_json() << ",\"health_checks\":[";

    for (std::size_t i = 0; i < health_checks.size(); ++i) {
        if (i > 0) {
            oss << ',';
        }
        oss << "{\"component\":\"" << json_escape(health_checks[i].component)
            << "\",\"status\":\"" << to_string(health_checks[i].status)
            << "\",\"detail\":\"" << json_escape(health_checks[i].detail) << "\"}";
    }
    oss << "],\"sanitized_logs\":[";
    for (std::size_t i = 0; i < sanitized_logs.size(); ++i) {
        if (i > 0) {
            oss << ',';
        }
        oss << sanitized_logs[i].to_json();
    }
    oss << "]}";
    return oss.str();
}

core::Result<void> DiagnosticBundle::write_to_file(const std::string& path) const {
    if (path.empty()) {
        return core::Result<void>::err(core::StatusCode::invalid_argument,
                                       "diagnostic bundle path must not be empty", "diagnose");
    }
    std::ofstream out(path, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        return core::Result<void>::err(core::StatusCode::io_error,
                                       "failed to open diagnostic bundle output file", "diagnose");
    }
    out << to_json() << '\n';
    if (!out.good()) {
        return core::Result<void>::err(core::StatusCode::io_error,
                                       "failed writing diagnostic bundle", "diagnose");
    }
    return core::Result<void>::ok();
}

}  // namespace kernex::monitor
