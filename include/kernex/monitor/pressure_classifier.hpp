#pragma once

#include "kernex/core/config.hpp"
#include "kernex/core/metrics.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace kernex::monitor {

enum class PressureState {
    unknown = 0,
    normal,
    elevated,
    high,
    critical
};

[[nodiscard]] constexpr std::string_view to_string(PressureState state) noexcept {
    switch (state) {
        case PressureState::unknown:
            return "unknown";
        case PressureState::normal:
            return "normal";
        case PressureState::elevated:
            return "elevated";
        case PressureState::high:
            return "high";
        case PressureState::critical:
            return "critical";
    }
    return "unknown";
}

struct PressureClassification {
    PressureState state{PressureState::unknown};
    std::string rule_id;
    std::string rationale;
    bool psi_used{false};
    bool stale{false};
    std::uint64_t window_ms{0};
    std::size_t samples_evaluated{0};
};

class PressureClassifier {
public:
    explicit PressureClassifier(core::MonitoringConfig config)
        : config_(std::move(config)) {}

    [[nodiscard]] PressureClassification classify(
        const std::vector<core::TelemetrySnapshot>& window,
        std::uint64_t now_monotonic_ns) const;

private:
    core::MonitoringConfig config_;
};

}  // namespace kernex::monitor
