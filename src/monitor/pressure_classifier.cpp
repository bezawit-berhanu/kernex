#include "kernex/monitor/pressure_classifier.hpp"

#include <algorithm>
#include <sstream>

namespace kernex::monitor {

namespace {

PressureState classify_single_snapshot(const core::TelemetrySnapshot& snap,
                                       const core::MonitoringConfig& cfg,
                                       bool& used_psi) {
    used_psi = (snap.psi.availability == core::StatusCode::ok && snap.psi.some_avg10.valid() &&
                snap.psi.full_avg10.valid());

    if (used_psi) {
        const double some10 = snap.psi.some_avg10.value;
        const double full10 = snap.psi.full_avg10.value;
        if (full10 >= cfg.psi_critical_full_avg10) {
            return PressureState::critical;
        }
        if (some10 >= cfg.psi_high_some_avg10) {
            return PressureState::high;
        }
        if (some10 >= cfg.psi_elevated_some_avg10) {
            return PressureState::elevated;
        }
        return PressureState::normal;
    }

    if (!snap.memory.utilization_percent.valid()) {
        return PressureState::unknown;
    }

    const double util = snap.memory.utilization_percent.value;
    if (util >= cfg.util_critical_pct) {
        return PressureState::critical;
    }
    if (util >= cfg.util_high_pct) {
        return PressureState::high;
    }
    if (util >= cfg.util_elevated_pct) {
        return PressureState::elevated;
    }
    return PressureState::normal;
}

}  // namespace

PressureClassification PressureClassifier::classify(
    const std::vector<core::TelemetrySnapshot>& window,
    std::uint64_t now_monotonic_ns) const {
    PressureClassification out;
    if (window.empty()) {
        out.state = PressureState::unknown;
        out.rule_id = "KX-RULE-EMPTY";
        out.rationale = "No telemetry samples available for classification.";
        return out;
    }

    const auto& latest = window.back();
    if (!latest.valid) {
        out.state = PressureState::unknown;
        out.rule_id = "KX-RULE-INVALID";
        out.rationale = "Latest telemetry snapshot has unavailable memory metrics.";
        return out;
    }

    if (now_monotonic_ns >= latest.monotonic_ns) {
        const std::uint64_t age_ms = (now_monotonic_ns - latest.monotonic_ns) / 1'000'000ULL;
        if (age_ms > config_.stale_threshold_ms) {
            out.state = PressureState::unknown;
            out.stale = true;
            out.rule_id = "KX-RULE-STALE";
            out.rationale = "Latest telemetry sample is stale (" + std::to_string(age_ms) +
                            " ms old, threshold " + std::to_string(config_.stale_threshold_ms) +
                            " ms).";
            return out;
        }
    }

    const std::size_t required = std::max<std::size_t>(1, config_.sustained_window_samples);
    const std::size_t eval_count = std::min(required, window.size());
    const std::size_t start_idx = window.size() - eval_count;

    out.samples_evaluated = eval_count;
    if (eval_count > 1 && latest.monotonic_ns >= window[start_idx].monotonic_ns) {
        out.window_ms = (latest.monotonic_ns - window[start_idx].monotonic_ns) / 1'000'000ULL;
    } else {
        out.window_ms = latest.sampling_interval_ms;
    }

    PressureState min_sustained = PressureState::critical;
    bool any_psi = false;
    for (std::size_t i = start_idx; i < window.size(); ++i) {
        bool used_psi = false;
        const PressureState s = classify_single_snapshot(window[i], config_, used_psi);
        any_psi = any_psi || used_psi;
        if (s == PressureState::unknown) {
            min_sustained = PressureState::unknown;
            break;
        }
        if (static_cast<int>(s) < static_cast<int>(min_sustained)) {
            min_sustained = s;
        }
    }

    out.psi_used = any_psi;
    if (eval_count < required && min_sustained > PressureState::normal) {
        out.state = PressureState::normal;
        out.rule_id = "KX-RULE-TRANSIENT-HOLD";
        out.rationale = "Insufficient sustained samples (" + std::to_string(eval_count) + "/" +
                        std::to_string(required) + "); holding normal until sustained.";
        return out;
    }

    out.state = min_sustained;
    if (out.psi_used) {
        switch (out.state) {
            case PressureState::critical:
                out.rule_id = "KX-RULE-PSI-CRITICAL";
                out.rationale = "Sustained PSI full_avg10 >= critical threshold.";
                break;
            case PressureState::high:
                out.rule_id = "KX-RULE-PSI-HIGH";
                out.rationale = "Sustained PSI some_avg10 >= high threshold.";
                break;
            case PressureState::elevated:
                out.rule_id = "KX-RULE-PSI-ELEVATED";
                out.rationale = "Sustained PSI some_avg10 >= elevated threshold.";
                break;
            case PressureState::normal:
                out.rule_id = "KX-RULE-PSI-NORMAL";
                out.rationale = "PSI memory pressure within normal bounds.";
                break;
            case PressureState::unknown:
                out.rule_id = "KX-RULE-UNKNOWN";
                out.rationale = "Unable to classify pressure.";
                break;
        }
    } else {
        switch (out.state) {
            case PressureState::critical:
                out.rule_id = "KX-RULE-UTIL-CRITICAL";
                out.rationale = "PSI unavailable; sustained memory utilization >= critical.";
                break;
            case PressureState::high:
                out.rule_id = "KX-RULE-UTIL-HIGH";
                out.rationale = "PSI unavailable; sustained memory utilization >= high.";
                break;
            case PressureState::elevated:
                out.rule_id = "KX-RULE-UTIL-ELEVATED";
                out.rationale = "PSI unavailable; sustained memory utilization >= elevated.";
                break;
            case PressureState::normal:
                out.rule_id = "KX-RULE-UTIL-NORMAL";
                out.rationale = "PSI unavailable; memory utilization within normal bounds.";
                break;
            case PressureState::unknown:
                out.rule_id = "KX-RULE-UNKNOWN";
                out.rationale = "Unable to classify memory state.";
                break;
        }
    }

    return out;
}

}  // namespace kernex::monitor
