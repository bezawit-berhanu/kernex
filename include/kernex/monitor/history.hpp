#pragma once

#include "kernex/core/metrics.hpp"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <vector>

namespace kernex::monitor {

class MetricHistory {
public:
    explicit MetricHistory(std::size_t capacity = 300);

    void push(core::TelemetrySnapshot snapshot);
    [[nodiscard]] std::optional<core::TelemetrySnapshot> latest() const;
    [[nodiscard]] std::vector<core::TelemetrySnapshot> recent(std::size_t count) const;
    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }
    [[nodiscard]] bool is_latest_stale(std::uint64_t now_monotonic_ns,
                                       std::uint64_t stale_threshold_ms) const;
    void clear();

private:
    std::size_t capacity_;
    mutable std::mutex mutex_;
    std::deque<core::TelemetrySnapshot> buffer_;
};

}  // namespace kernex::monitor
