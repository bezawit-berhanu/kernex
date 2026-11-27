#include "kernex/monitor/history.hpp"

#include <algorithm>

namespace kernex::monitor {

MetricHistory::MetricHistory(std::size_t capacity)
    : capacity_(capacity == 0 ? 1 : capacity) {}

void MetricHistory::push(core::TelemetrySnapshot snapshot) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (buffer_.size() >= capacity_) {
        buffer_.pop_front();
    }
    buffer_.push_back(std::move(snapshot));
}

std::optional<core::TelemetrySnapshot> MetricHistory::latest() const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (buffer_.empty()) {
        return std::nullopt;
    }
    return buffer_.back();
}

std::vector<core::TelemetrySnapshot> MetricHistory::recent(std::size_t count) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (buffer_.empty() || count == 0) {
        return {};
    }
    const std::size_t n = std::min(count, buffer_.size());
    return {buffer_.end() - static_cast<std::ptrdiff_t>(n), buffer_.end()};
}

std::size_t MetricHistory::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return buffer_.size();
}

bool MetricHistory::is_latest_stale(std::uint64_t now_monotonic_ns,
                                    std::uint64_t stale_threshold_ms) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (buffer_.empty()) {
        return true;
    }
    const std::uint64_t latest_ns = buffer_.back().monotonic_ns;
    if (now_monotonic_ns < latest_ns) {
        return false;
    }
    const std::uint64_t age_ms = (now_monotonic_ns - latest_ns) / 1'000'000ULL;
    return age_ms > stale_threshold_ms;
}

void MetricHistory::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    buffer_.clear();
}

}  // namespace kernex::monitor
