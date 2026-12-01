#pragma once

#include "kernex/core/result.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

namespace kernex::core {

struct MonitoringConfig {
    std::uint32_t schema_version{2};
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

    // Resource limits & retention (KX-15)
    std::uint64_t max_local_memory_budget_mb{512};
    std::uint64_t max_remote_memory_budget_mb{0};
    std::size_t retention_metric_rows{1000};
    std::size_t retention_event_rows{1000};

    // Feature flags (KX-15) - safe defaults
    bool enable_local_compression{false};
    bool enable_remote_memory{false};
    bool enable_diagnostics_export{true};

    [[nodiscard]] Result<void> validate() const;
    [[nodiscard]] Result<void> set_key(std::string_view key, std::string_view value);
    [[nodiscard]] Result<std::string> get_key(std::string_view key) const;
    [[nodiscard]] std::string to_json() const;
};

}  // namespace kernex::core
