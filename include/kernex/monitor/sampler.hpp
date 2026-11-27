#pragma once

#include "kernex/core/clock.hpp"
#include "kernex/core/config.hpp"
#include "kernex/core/logging.hpp"
#include "kernex/core/metrics.hpp"
#include "kernex/monitor/history.hpp"
#include "kernex/platform/adapter.hpp"

#include <cstddef>

namespace kernex::monitor {

class MonitorSampler {
public:
    MonitorSampler(const platform::IPlatformAdapter& adapter,
                   const core::IClock& clock,
                   const core::MonitoringConfig& config,
                   core::Logger* logger = nullptr);

    core::TelemetrySnapshot sample_once(std::size_t max_processes = 10);

    [[nodiscard]] const MetricHistory& history() const noexcept { return history_; }
    [[nodiscard]] MetricHistory& history() noexcept { return history_; }

private:
    const platform::IPlatformAdapter& adapter_;
    const core::IClock& clock_;
    core::MonitoringConfig config_;
    core::Logger* logger_;
    MetricHistory history_;
};

}  // namespace kernex::monitor
