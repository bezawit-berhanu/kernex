#include "kernex/service/health.hpp"

namespace kernex::service {

void ServiceHealthTracker::mark_running(std::int64_t pid, std::uint64_t now_mono_ns) {
    pid_ = pid;
    start_mono_ns_ = now_mono_ns;
    state_ = core::ServiceState::running;
    consecutive_failures_ = 0;
}

void ServiceHealthTracker::record_sample_result(bool valid, std::string wall_iso8601) {
    last_sample_iso8601_ = std::move(wall_iso8601);
    if (valid) {
        consecutive_failures_ = 0;
        if (state_ == core::ServiceState::degraded) {
            state_ = core::ServiceState::running;
        }
    } else {
        ++consecutive_failures_;
        if (consecutive_failures_ >= 3 && state_ == core::ServiceState::running) {
            state_ = core::ServiceState::degraded;
        }
    }
}

void ServiceHealthTracker::mark_stopped() {
    state_ = core::ServiceState::stopped;
}

core::ServiceStatus ServiceHealthTracker::status(std::uint64_t now_mono_ns) const {
    core::ServiceStatus st;
    st.state = state_;
    st.pid = pid_;
    if (state_ == core::ServiceState::running || state_ == core::ServiceState::degraded) {
        st.uptime_seconds =
            (now_mono_ns >= start_mono_ns_) ? ((now_mono_ns - start_mono_ns_) / 1'000'000'000ULL) : 0;
    }
    st.last_sample_iso8601 = last_sample_iso8601_;
    st.health_summary = (state_ == core::ServiceState::degraded)
                            ? "Degraded: consecutive unavailable samples"
                            : std::string(core::to_string(state_));
    return st;
}

}  // namespace kernex::service
