#pragma once

#include "kernex/core/result.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

namespace kernex::core {

struct MonitoringConfig {
    std::uint32_t schema_version{1};
    std::uint64_t sampling_interval_ms{2000};
    std::size_t history_capacity{300};
    std::uint64_t stale_threshold_ms{10000};

    double psi_elevated_some_avg10{5.0};
    double psi_high_some_avg10{20.0};
    double psi_critical_full_avg10{15.0};

    double util_elevated_pct{75.0};
    double util_high_pct{88.0};
    double util_critical_pct{95.0};

    std::size_t sustained_window_samples{3};
    std::string policy_profile{"conservative"};
    std::string db_path{"kernex.db"};

    [[nodiscard]] Result<void> validate() const;
    [[nodiscard]] std::string to_json() const;
};

}  // namespace kernex::core
