#pragma once

#include "kernex/core/capability.hpp"
#include "kernex/core/metrics.hpp"
#include "kernex/core/tier.hpp"

#include <memory>

namespace kernex::platform {

class IPlatformAdapter : public core::ICapabilityProvider,
                         public core::IMemoryMetricsProvider,
                         public core::ITierDiscovery {
public:
    ~IPlatformAdapter() override = default;
    [[nodiscard]] virtual std::string_view adapter_name() const noexcept = 0;
};

[[nodiscard]] std::unique_ptr<IPlatformAdapter> create_host_platform_adapter();

}  // namespace kernex::platform
