#include "kernex/core/config.hpp"

#include <sstream>

namespace kernex::core {

Result<void> MonitoringConfig::validate() const {
    if (sampling_interval_ms < 100 || sampling_interval_ms > 3600000) {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "sampling_interval_ms must be between 100 and 3600000",
                                 "config");
    }
    if (history_capacity == 0 || history_capacity > 100000) {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "history_capacity must be between 1 and 100000",
                                 "config");
    }
    if (stale_threshold_ms < sampling_interval_ms) {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "stale_threshold_ms must be >= sampling_interval_ms",
                                 "config");
    }
    if (psi_elevated_some_avg10 < 0.0 || psi_high_some_avg10 < psi_elevated_some_avg10 ||
        psi_critical_full_avg10 < 0.0) {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "invalid PSI pressure thresholds", "config");
    }
    if (util_elevated_pct <= 0.0 || util_high_pct <= util_elevated_pct ||
        util_critical_pct <= util_high_pct || util_critical_pct > 100.0) {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "invalid memory utilization thresholds", "config");
    }
    if (sustained_window_samples == 0 || sustained_window_samples > history_capacity) {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "sustained_window_samples must be in [1, history_capacity]",
                                 "config");
    }
    if (policy_profile != "conservative" && policy_profile != "balanced" &&
        policy_profile != "capacity-focused") {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "policy_profile must be conservative, balanced, or capacity-focused",
                                 "config");
    }
    return Result<void>::ok();
}

std::string MonitoringConfig::to_json() const {
    std::ostringstream oss;
    oss << "{\"schema_version\":" << schema_version
        << ",\"sampling_interval_ms\":" << sampling_interval_ms
        << ",\"history_capacity\":" << history_capacity
        << ",\"stale_threshold_ms\":" << stale_threshold_ms
        << ",\"psi_elevated_some_avg10\":" << psi_elevated_some_avg10
        << ",\"psi_high_some_avg10\":" << psi_high_some_avg10
        << ",\"psi_critical_full_avg10\":" << psi_critical_full_avg10
        << ",\"util_elevated_pct\":" << util_elevated_pct
        << ",\"util_high_pct\":" << util_high_pct
        << ",\"util_critical_pct\":" << util_critical_pct
        << ",\"sustained_window_samples\":" << sustained_window_samples
        << ",\"policy_profile\":\"" << policy_profile << "\""
        << ",\"db_path\":\"" << db_path << "\"}";
    return oss.str();
}

}  // namespace kernex::core
