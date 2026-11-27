#pragma once

#include "kernex/core/result.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace kernex::core {

enum class ServiceState {
    unknown = 0,
    stopped,
    starting,
    running,
    stopping,
    degraded,
    failed,
    unsupported
};

[[nodiscard]] constexpr std::string_view to_string(ServiceState state) noexcept {
    switch (state) {
        case ServiceState::unknown:
            return "unknown";
        case ServiceState::stopped:
            return "stopped";
        case ServiceState::starting:
            return "starting";
        case ServiceState::running:
            return "running";
        case ServiceState::stopping:
            return "stopping";
        case ServiceState::degraded:
            return "degraded";
        case ServiceState::failed:
            return "failed";
        case ServiceState::unsupported:
            return "unsupported";
    }
    return "unknown";
}

struct ServiceStatus {
    ServiceState state{ServiceState::stopped};
    std::int64_t pid{0};
    std::uint64_t uptime_seconds{0};
    std::string last_sample_iso8601;
    std::string health_summary;
};

class IServiceLifecycle {
public:
    virtual ~IServiceLifecycle() = default;
    [[nodiscard]] virtual Result<void> start() = 0;
    [[nodiscard]] virtual Result<void> stop() = 0;
    [[nodiscard]] virtual Result<void> restart() = 0;
    [[nodiscard]] virtual ServiceStatus status() const = 0;
};

}  // namespace kernex::core
