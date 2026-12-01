#pragma once

#include "kernex/core/capability.hpp"
#include "kernex/core/result.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace kernex::core {

enum class TierKind {
    physical_ram = 0,
    local_compressed,
    local_swap,
    remote_memory
};

[[nodiscard]] constexpr std::string_view to_string(TierKind kind) noexcept {
    switch (kind) {
        case TierKind::physical_ram:
            return "physical_ram";
        case TierKind::local_compressed:
            return "local_compressed";
        case TierKind::local_swap:
            return "local_swap";
        case TierKind::remote_memory:
            return "remote_memory";
    }
    return "physical_ram";
}

struct MemoryTierInfo {
    TierKind kind{TierKind::physical_ram};
    std::string name;
    CapabilityState state{CapabilityState::unavailable};
    std::uint64_t capacity_bytes{0};
    std::uint64_t used_bytes{0};
    std::uint64_t available_bytes{0};
    bool is_local{true};
    std::string notes;
};

struct SwapDeviceInfo {
    std::string device;
    std::string type;
    std::uint64_t size_bytes{0};
    std::uint64_t used_bytes{0};
    std::int32_t priority{0};
};

struct ZramDeviceInfo {
    std::string name;
    std::uint64_t disksize_bytes{0};
    std::uint64_t orig_data_bytes{0};
    std::uint64_t compr_data_bytes{0};
    std::uint64_t mem_used_total_bytes{0};
    std::string comp_algorithm;
    double compression_ratio{0.0};
};

struct ZswapStatus {
    StatusCode availability{StatusCode::unsupported};
    bool enabled{false};
    std::string compressor;
    std::uint32_t max_pool_percent{0};
    std::string zpool;
};

class ITierDiscovery {
public:
    virtual ~ITierDiscovery() = default;
    [[nodiscard]] virtual std::vector<MemoryTierInfo> discover_tiers() const = 0;
};

}  // namespace kernex::core
