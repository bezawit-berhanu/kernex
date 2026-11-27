#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace kernex::core {

enum class CapabilityState {
    supported,
    unsupported,
    unavailable,
    permission_denied,
    disabled
};

[[nodiscard]] constexpr std::string_view to_string(CapabilityState state) noexcept {
    switch (state) {
        case CapabilityState::supported:
            return "supported";
        case CapabilityState::unsupported:
            return "unsupported";
        case CapabilityState::unavailable:
            return "unavailable";
        case CapabilityState::permission_denied:
            return "permission_denied";
        case CapabilityState::disabled:
            return "disabled";
    }
    return "unavailable";
}

struct PlatformCapability {
    std::string name;
    CapabilityState state{CapabilityState::unavailable};
    std::string detail;
    std::string platform;
};

struct CapabilityReport {
    std::string os_name;
    std::string arch;
    std::string kernel_version;
    std::string service_manager;
    std::vector<PlatformCapability> capabilities;

    [[nodiscard]] std::optional<PlatformCapability> find(std::string_view name) const;
    [[nodiscard]] std::string to_json() const;
};

class ICapabilityProvider {
public:
    virtual ~ICapabilityProvider() = default;
    [[nodiscard]] virtual CapabilityReport query_capabilities() const = 0;
};

}  // namespace kernex::core
