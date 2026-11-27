#pragma once

#include "kernex/core/metrics.hpp"
#include "kernex/monitor/pressure_classifier.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace kernex::monitor {

struct DiagnosisReport {
    PressureClassification classification;
    std::optional<double> mem_utilization_pct;
    std::optional<double> psi_some_avg10;
    std::optional<double> psi_full_avg10;
    std::optional<double> cpu_iowait_pct;
    std::vector<core::ProcessMemoryInfo> candidate_processes;
    std::string summary;
    std::string recommendation;
    std::string disclaimer;

    [[nodiscard]] std::string to_json() const;
};

class DiagnosisEngine {
public:
    explicit DiagnosisEngine(core::MonitoringConfig config)
        : classifier_(std::move(config)) {}

    [[nodiscard]] DiagnosisReport diagnose(
        const std::vector<core::TelemetrySnapshot>& window,
        std::uint64_t now_monotonic_ns) const;

private:
    PressureClassifier classifier_;
};

}  // namespace kernex::monitor
