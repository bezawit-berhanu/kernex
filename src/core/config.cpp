#include "kernex/core/config.hpp"

#include <charconv>
#include <cstdlib>
#include <sstream>

namespace kernex::core {

namespace {

bool parse_u64_strict(std::string_view s, std::uint64_t& out) {
    if (s.empty() || s.front() == '-') {
        return false;
    }
    const char* begin = s.data();
    const char* end = s.data() + s.size();
    auto [ptr, ec] = std::from_chars(begin, end, out);
    return ec == std::errc{} && ptr == end;
}

bool parse_double_strict(std::string_view s, double& out) {
    if (s.empty()) {
        return false;
    }
    const std::string tmp(s);
    char* end_ptr = nullptr;
    const double val = std::strtod(tmp.c_str(), &end_ptr);
    if (end_ptr == tmp.c_str() || *end_ptr != '\0') {
        return false;
    }
    out = val;
    return true;
}

bool parse_bool_strict(std::string_view s, bool& out) {
    if (s == "true" || s == "1" || s == "yes") {
        out = true;
        return true;
    }
    if (s == "false" || s == "0" || s == "no") {
        out = false;
        return true;
    }
    return false;
}

}  // namespace

Result<void> MonitoringConfig::validate() const {
    if (schema_version == 0 || schema_version > 2) {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "schema_version must be 1 or 2", "config");
    }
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
    if (max_local_memory_budget_mb < 64 || max_local_memory_budget_mb > 65536) {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "max_local_memory_budget_mb must be between 64 and 65536",
                                 "config");
    }
    if (max_remote_memory_budget_mb > 1048576) {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "max_remote_memory_budget_mb must be <= 1048576", "config");
    }
    if (retention_metric_rows < 10 || retention_metric_rows > 1000000) {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "retention_metric_rows must be between 10 and 1000000", "config");
    }
    if (retention_event_rows < 10 || retention_event_rows > 1000000) {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "retention_event_rows must be between 10 and 1000000", "config");
    }
    return Result<void>::ok();
}

Result<void> MonitoringConfig::set_key(std::string_view key, std::string_view value) {
    MonitoringConfig candidate = *this;
    std::uint64_t uval = 0;
    double dval = 0.0;
    bool bval = false;

    if (key == "sampling_interval_ms") {
        if (!parse_u64_strict(value, uval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "sampling_interval_ms expects an unsigned integer", "config");
        }
        candidate.sampling_interval_ms = uval;
    } else if (key == "history_capacity") {
        if (!parse_u64_strict(value, uval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "history_capacity expects an unsigned integer", "config");
        }
        candidate.history_capacity = static_cast<std::size_t>(uval);
    } else if (key == "stale_threshold_ms") {
        if (!parse_u64_strict(value, uval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "stale_threshold_ms expects an unsigned integer", "config");
        }
        candidate.stale_threshold_ms = uval;
    } else if (key == "psi.elevated") {
        if (!parse_double_strict(value, dval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "psi.elevated expects a floating-point number", "config");
        }
        candidate.psi_elevated_some_avg10 = dval;
    } else if (key == "psi.high") {
        if (!parse_double_strict(value, dval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "psi.high expects a floating-point number", "config");
        }
        candidate.psi_high_some_avg10 = dval;
    } else if (key == "psi.critical") {
        if (!parse_double_strict(value, dval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "psi.critical expects a floating-point number", "config");
        }
        candidate.psi_critical_full_avg10 = dval;
    } else if (key == "util.elevated") {
        if (!parse_double_strict(value, dval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "util.elevated expects a floating-point number", "config");
        }
        candidate.util_elevated_pct = dval;
    } else if (key == "util.high") {
        if (!parse_double_strict(value, dval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "util.high expects a floating-point number", "config");
        }
        candidate.util_high_pct = dval;
    } else if (key == "util.critical") {
        if (!parse_double_strict(value, dval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "util.critical expects a floating-point number", "config");
        }
        candidate.util_critical_pct = dval;
    } else if (key == "sustained_window_samples") {
        if (!parse_u64_strict(value, uval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "sustained_window_samples expects an unsigned integer",
                                     "config");
        }
        candidate.sustained_window_samples = static_cast<std::size_t>(uval);
    } else if (key == "policy_profile" || key == "policy") {
        candidate.policy_profile = std::string(value);
    } else if (key == "max_local_memory_budget_mb") {
        if (!parse_u64_strict(value, uval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "max_local_memory_budget_mb expects an unsigned integer",
                                     "config");
        }
        candidate.max_local_memory_budget_mb = uval;
    } else if (key == "max_remote_memory_budget_mb") {
        if (!parse_u64_strict(value, uval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "max_remote_memory_budget_mb expects an unsigned integer",
                                     "config");
        }
        candidate.max_remote_memory_budget_mb = uval;
    } else if (key == "retention_metric_rows") {
        if (!parse_u64_strict(value, uval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "retention_metric_rows expects an unsigned integer", "config");
        }
        candidate.retention_metric_rows = static_cast<std::size_t>(uval);
    } else if (key == "retention_event_rows") {
        if (!parse_u64_strict(value, uval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "retention_event_rows expects an unsigned integer", "config");
        }
        candidate.retention_event_rows = static_cast<std::size_t>(uval);
    } else if (key == "enable_local_compression") {
        if (!parse_bool_strict(value, bval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "enable_local_compression expects true/false", "config");
        }
        candidate.enable_local_compression = bval;
    } else if (key == "enable_remote_memory") {
        if (!parse_bool_strict(value, bval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "enable_remote_memory expects true/false", "config");
        }
        candidate.enable_remote_memory = bval;
    } else if (key == "enable_diagnostics_export") {
        if (!parse_bool_strict(value, bval)) {
            return Result<void>::err(StatusCode::invalid_argument,
                                     "enable_diagnostics_export expects true/false", "config");
        }
        candidate.enable_diagnostics_export = bval;
    } else {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "unknown configuration key: " + std::string(key), "config");
    }

    auto val_res = candidate.validate();
    if (!val_res) {
        return val_res;
    }
    *this = std::move(candidate);
    return Result<void>::ok();
}

Result<std::string> MonitoringConfig::get_key(std::string_view key) const {
    if (key == "schema_version") {
        return Result<std::string>::ok(std::to_string(schema_version));
    }
    if (key == "sampling_interval_ms") {
        return Result<std::string>::ok(std::to_string(sampling_interval_ms));
    }
    if (key == "history_capacity") {
        return Result<std::string>::ok(std::to_string(history_capacity));
    }
    if (key == "stale_threshold_ms") {
        return Result<std::string>::ok(std::to_string(stale_threshold_ms));
    }
    if (key == "policy_profile" || key == "policy") {
        return Result<std::string>::ok(policy_profile);
    }
    if (key == "max_local_memory_budget_mb") {
        return Result<std::string>::ok(std::to_string(max_local_memory_budget_mb));
    }
    if (key == "max_remote_memory_budget_mb") {
        return Result<std::string>::ok(std::to_string(max_remote_memory_budget_mb));
    }
    if (key == "retention_metric_rows") {
        return Result<std::string>::ok(std::to_string(retention_metric_rows));
    }
    if (key == "retention_event_rows") {
        return Result<std::string>::ok(std::to_string(retention_event_rows));
    }
    if (key == "enable_local_compression") {
        return Result<std::string>::ok(enable_local_compression ? "true" : "false");
    }
    if (key == "enable_remote_memory") {
        return Result<std::string>::ok(enable_remote_memory ? "true" : "false");
    }
    if (key == "enable_diagnostics_export") {
        return Result<std::string>::ok(enable_diagnostics_export ? "true" : "false");
    }
    return Result<std::string>::err(StatusCode::not_found,
                                    "unknown configuration key: " + std::string(key), "config");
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
        << ",\"db_path\":\"" << db_path << "\""
        << ",\"max_local_memory_budget_mb\":" << max_local_memory_budget_mb
        << ",\"max_remote_memory_budget_mb\":" << max_remote_memory_budget_mb
        << ",\"retention_metric_rows\":" << retention_metric_rows
        << ",\"retention_event_rows\":" << retention_event_rows
        << ",\"enable_local_compression\":" << (enable_local_compression ? "true" : "false")
        << ",\"enable_remote_memory\":" << (enable_remote_memory ? "true" : "false")
        << ",\"enable_diagnostics_export\":" << (enable_diagnostics_export ? "true" : "false")
        << "}";
    return oss.str();
}

}  // namespace kernex::core
