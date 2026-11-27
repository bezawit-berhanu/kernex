#pragma once

#include "kernex/core/capability.hpp"
#include "kernex/core/metrics.hpp"
#include "kernex/core/tier.hpp"
#include "kernex/monitor/diagnosis.hpp"

#include <string>
#include <vector>

namespace kernex::cli {

[[nodiscard]] std::string format_bytes_human(std::uint64_t bytes);

[[nodiscard]] std::string format_status_text(
    const core::TelemetrySnapshot& snap,
    const core::CapabilityReport& caps,
    const std::vector<core::MemoryTierInfo>& tiers,
    const monitor::DiagnosisReport& diag,
    bool service_active);

[[nodiscard]] std::string format_status_json(
    const core::TelemetrySnapshot& snap,
    const core::CapabilityReport& caps,
    const std::vector<core::MemoryTierInfo>& tiers,
    const monitor::DiagnosisReport& diag,
    bool service_active);

}  // namespace kernex::cli
