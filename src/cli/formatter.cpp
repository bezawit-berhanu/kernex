#include "kernex/cli/formatter.hpp"

#include <iomanip>
#include <sstream>

namespace kernex::cli {

namespace {

std::string json_escape(std::string_view input) {
    std::string out;
    out.reserve(input.size() + 8);
    for (const char ch : input) {
        if (ch == '"') {
            out += "\\\"";
        } else if (ch == '\\') {
            out += "\\\\";
        } else if (ch == '\n') {
            out += "\\n";
        } else {
            out += ch;
        }
    }
    return out;
}

template <typename T>
std::string format_metric_u64(const core::MetricValue<T>& m, bool human_bytes = true) {
    if (!m.valid()) {
        return "[" + std::string(core::to_string(m.status)) + "]";
    }
    return human_bytes ? format_bytes_human(static_cast<std::uint64_t>(m.value))
                       : std::to_string(m.value);
}

std::string format_metric_pct(const core::MetricValue<double>& m) {
    if (!m.valid()) {
        return "[" + std::string(core::to_string(m.status)) + "]";
    }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << m.value << "%";
    return oss.str();
}

}  // namespace

std::string format_bytes_human(std::uint64_t bytes) {
    static constexpr const char* kUnits[] = {"B", "KiB", "MiB", "GiB", "TiB"};
    double val = static_cast<double>(bytes);
    std::size_t idx = 0;
    while (val >= 1024.0 && idx < 4) {
        val /= 1024.0;
        ++idx;
    }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(idx == 0 ? 0 : 2) << val << ' ' << kUnits[idx];
    return oss.str();
}

std::string format_status_text(
    const core::TelemetrySnapshot& snap,
    const core::CapabilityReport& caps,
    const std::vector<core::MemoryTierInfo>& tiers,
    const monitor::DiagnosisReport& diag,
    bool service_active) {
    std::ostringstream oss;
    oss << "KERNEX Status\n"
        << "  Service:       " << (service_active ? "active" : "inactive (direct adapter)") << '\n'
        << "  Platform:      " << caps.os_name << " (" << caps.arch << ", kernel "
        << caps.kernel_version << ")\n"
        << "  Adapter:       " << snap.source << '\n'
        << "  Timestamp:     " << snap.wall_timestamp_iso8601 << '\n'
        << "\nMemory:\n"
        << "  Total RAM:     " << format_metric_u64(snap.memory.total_bytes) << '\n'
        << "  Available RAM: " << format_metric_u64(snap.memory.available_bytes) << '\n'
        << "  Used RAM:      " << format_metric_u64(snap.memory.used_bytes) << '\n'
        << "  Utilization:   " << format_metric_pct(snap.memory.utilization_percent) << '\n'
        << "\nMemory Pressure (PSI):\n";

    if (snap.psi.availability == core::StatusCode::ok) {
        oss << std::fixed << std::setprecision(2)
            << "  some avg10/60/300: " << snap.psi.some_avg10.value << " / "
            << snap.psi.some_avg60.value << " / " << snap.psi.some_avg300.value << '\n'
            << "  full avg10/60/300: " << snap.psi.full_avg10.value << " / "
            << snap.psi.full_avg60.value << " / " << snap.psi.full_avg300.value << '\n';
    } else {
        oss << "  PSI:           [" << core::to_string(snap.psi.availability) << "]\n";
    }

    oss << "\nCPU & Disk I/O:\n"
        << "  CPU Util:      " << format_metric_pct(snap.cpu.utilization_percent) << '\n'
        << "  CPU IOwait:    " << format_metric_pct(snap.cpu.iowait_percent) << '\n'
        << "  Disk Reads:    " << format_metric_u64(snap.disk_io.reads_completed, false) << '\n'
        << "  Disk Writes:   " << format_metric_u64(snap.disk_io.writes_completed, false) << '\n';

    oss << "\nLocal Tiers:\n";
    for (const auto& t : tiers) {
        oss << "  - " << t.name << " (" << core::to_string(t.kind)
            << "): state=" << core::to_string(t.state);
        if (t.state == core::CapabilityState::supported) {
            oss << ", capacity=" << format_bytes_human(t.capacity_bytes)
                << ", available=" << format_bytes_human(t.available_bytes);
        }
        oss << '\n';
    }

    oss << "\nDiagnosis:\n"
        << "  State:         " << monitor::to_string(diag.classification.state) << " ("
        << diag.classification.rule_id << ")\n"
        << "  Summary:       " << diag.summary << '\n'
        << "  Action:        " << diag.recommendation << '\n'
        << "  Note:          " << diag.disclaimer << '\n';

    return oss.str();
}

std::string format_status_json(
    const core::TelemetrySnapshot& snap,
    const core::CapabilityReport& caps,
    const std::vector<core::MemoryTierInfo>& tiers,
    const monitor::DiagnosisReport& diag,
    bool service_active) {
    std::ostringstream oss;
    oss << "{\"service_active\":" << (service_active ? "true" : "false")
        << ",\"timestamp\":\"" << json_escape(snap.wall_timestamp_iso8601) << "\""
        << ",\"monotonic_ns\":" << snap.monotonic_ns
        << ",\"source\":\"" << json_escape(snap.source) << "\""
        << ",\"valid\":" << (snap.valid ? "true" : "false")
        << ",\"memory\":{"
        << "\"total_bytes\":"
        << (snap.memory.total_bytes.valid() ? std::to_string(snap.memory.total_bytes.value)
                                           : "null")
        << ",\"total_status\":\"" << core::to_string(snap.memory.total_bytes.status) << "\""
        << ",\"available_bytes\":"
        << (snap.memory.available_bytes.valid() ? std::to_string(snap.memory.available_bytes.value)
                                               : "null")
        << ",\"available_status\":\"" << core::to_string(snap.memory.available_bytes.status) << "\""
        << ",\"utilization_percent\":"
        << (snap.memory.utilization_percent.valid()
                ? std::to_string(snap.memory.utilization_percent.value)
                : "null")
        << "}"
        << ",\"psi\":{\"status\":\"" << core::to_string(snap.psi.availability) << "\""
        << ",\"some_avg10\":"
        << (snap.psi.some_avg10.valid() ? std::to_string(snap.psi.some_avg10.value) : "null")
        << ",\"full_avg10\":"
        << (snap.psi.full_avg10.valid() ? std::to_string(snap.psi.full_avg10.value) : "null")
        << "}"
        << ",\"capabilities\":" << caps.to_json()
        << ",\"tiers\":[";
    for (std::size_t i = 0; i < tiers.size(); ++i) {
        if (i > 0) {
            oss << ',';
        }
        oss << "{\"kind\":\"" << core::to_string(tiers[i].kind) << "\",\"name\":\""
            << json_escape(tiers[i].name) << "\",\"state\":\""
            << core::to_string(tiers[i].state) << "\",\"capacity_bytes\":"
            << tiers[i].capacity_bytes << ",\"available_bytes\":" << tiers[i].available_bytes
            << ",\"is_local\":" << (tiers[i].is_local ? "true" : "false") << "}";
    }
    oss << "],\"diagnosis\":" << diag.to_json() << "}";
    return oss.str();
}

}  // namespace kernex::cli
