#pragma once

#include "kernex/core/service_lifecycle.hpp"

#include <cstdint>
#include <string>

namespace kernex::service {

class ServiceHealthTracker {
public:
    explicit ServiceHealthTracker(std::uint64_t start_monotonic_ns = 0)
        : start_mono_ns_(start_monotonic_ns) {}

    void mark_running(std::int64_t pid, std::uint64_t now_mono_ns);
    void record_sample_result(bool valid, std::string wall_iso8601);
    void mark_stopped();

    [[nodiscard]] core::ServiceStatus status(std::uint64_t now_mono_ns) const;

private:
    std::uint64_t start_mono_ns_{0};
    core::ServiceState state_{core::ServiceState::stopped};
    std::int64_t pid_{0};
    std::uint64_t consecutive_failures_{0};
    std::string last_sample_iso8601_;
};

}  // namespace kernex::service
