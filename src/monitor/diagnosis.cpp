#include "kernex/monitor/diagnosis.hpp"

#include <algorithm>
#include <sstream>

namespace kernex::monitor {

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

}  // namespace

std::string DiagnosisReport::to_json() const {
    std::ostringstream oss;
    oss << "{\"pressure_state\":\"" << to_string(classification.state) << "\",\"rule_id\":\""
        << json_escape(classification.rule_id) << "\",\"rationale\":\""
        << json_escape(classification.rationale) << "\",\"psi_used\":"
        << (classification.psi_used ? "true" : "false")
        << ",\"stale\":" << (classification.stale ? "true" : "false")
        << ",\"window_ms\":" << classification.window_ms
        << ",\"samples_evaluated\":" << classification.samples_evaluated
        << ",\"summary\":\"" << json_escape(summary) << "\",\"recommendation\":\""
        << json_escape(recommendation) << "\",\"disclaimer\":\"" << json_escape(disclaimer)
        << "\"}";
    return oss.str();
}

DiagnosisReport DiagnosisEngine::diagnose(
    const std::vector<core::TelemetrySnapshot>& window,
    std::uint64_t now_monotonic_ns) const {
    DiagnosisReport report;
    report.classification = classifier_.classify(window, now_monotonic_ns);
    report.disclaimer =
        "High memory utilization alone does not prove a memory leak; OS page cache and active "
        "working sets are normal.";

    if (!window.empty()) {
        const auto& latest = window.back();
        if (latest.memory.utilization_percent.valid()) {
            report.mem_utilization_pct = latest.memory.utilization_percent.value;
        }
        if (latest.psi.availability == core::StatusCode::ok && latest.psi.some_avg10.valid()) {
            report.psi_some_avg10 = latest.psi.some_avg10.value;
            report.psi_full_avg10 = latest.psi.full_avg10.value;
        }
        if (latest.cpu.iowait_percent.valid()) {
            report.cpu_iowait_pct = latest.cpu.iowait_percent.value;
        }

        const std::size_t top_n = std::min<std::size_t>(5, latest.processes.size());
        for (std::size_t i = 0; i < top_n; ++i) {
            if (latest.processes[i].access_status == core::StatusCode::ok) {
                report.candidate_processes.push_back(latest.processes[i]);
            }
        }
    }

    switch (report.classification.state) {
        case PressureState::normal:
            report.summary = "Memory pressure is normal.";
            report.recommendation = "No intervention needed; continue passive observation.";
            break;
        case PressureState::elevated:
            report.summary = "Sustained elevated memory pressure observed.";
            report.recommendation =
                "Inspect top RSS processes and monitor PSI trends; no automated action enabled.";
            break;
        case PressureState::high:
            report.summary = "Sustained high memory pressure observed.";
            if (report.cpu_iowait_pct && *report.cpu_iowait_pct >= 15.0) {
                report.summary += " Elevated CPU iowait correlates with backing I/O.";
            }
            report.recommendation =
                "Review candidate processes and local swap/compression headroom.";
            break;
        case PressureState::critical:
            report.summary = "Critical memory pressure observed.";
            if (!window.empty() && window.back().vmstat.pgmajfault.valid() &&
                window.back().vmstat.pgmajfault.value > 0) {
                report.summary += " Major page faults observed in vmstat.";
            }
            report.recommendation =
                "Reduce active workload demand or verify local swap/reclaim availability.";
            break;
        case PressureState::unknown:
            report.summary = "Memory pressure state is unknown due to stale or unavailable metrics.";
            report.recommendation = "Verify platform adapter permissions and sampler health.";
            break;
    }

    return report;
}

}  // namespace kernex::monitor
