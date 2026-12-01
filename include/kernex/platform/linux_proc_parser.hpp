#pragma once

#include "kernex/core/metrics.hpp"
#include "kernex/core/result.hpp"
#include "kernex/core/tier.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace kernex::platform {

struct RawCpuTimes {
    std::uint64_t user{0};
    std::uint64_t nice{0};
    std::uint64_t system{0};
    std::uint64_t idle{0};
    std::uint64_t iowait{0};
    std::uint64_t irq{0};
    std::uint64_t softirq{0};
    std::uint64_t steal{0};
    std::uint32_t core_count{0};

    [[nodiscard]] std::uint64_t total() const noexcept {
        return user + nice + system + idle + iowait + irq + softirq + steal;
    }
    [[nodiscard]] std::uint64_t idle_all() const noexcept { return idle + iowait; }
};

[[nodiscard]] core::SystemMemoryMetrics parse_proc_meminfo(
    std::string_view content,
    std::uint64_t monotonic_ns = 0,
    std::string_view source = "/proc/meminfo");

[[nodiscard]] core::PsiResourceMetrics parse_proc_psi_memory(
    std::string_view content,
    std::uint64_t monotonic_ns = 0,
    std::string_view source = "/proc/pressure/memory");

[[nodiscard]] core::Result<RawCpuTimes> parse_proc_stat_cpu(
    std::string_view content,
    std::string_view source = "/proc/stat");

[[nodiscard]] core::CpuMetrics compute_cpu_delta(
    const RawCpuTimes& prev,
    const RawCpuTimes& curr,
    std::uint64_t monotonic_ns = 0,
    std::string_view source = "/proc/stat");

[[nodiscard]] core::DiskIoMetrics parse_proc_diskstats(
    std::string_view content,
    std::uint64_t monotonic_ns = 0,
    std::string_view source = "/proc/diskstats");

[[nodiscard]] core::VmstatMetrics parse_proc_vmstat(
    std::string_view content,
    std::uint64_t monotonic_ns = 0,
    std::string_view source = "/proc/vmstat");

[[nodiscard]] core::LoadAvgMetrics parse_proc_loadavg(
    std::string_view content,
    std::uint64_t monotonic_ns = 0,
    std::string_view source = "/proc/loadavg");

[[nodiscard]] core::ProcessMemoryInfo parse_proc_pid_status(
    std::int32_t pid,
    std::string_view content,
    std::uint64_t monotonic_ns = 0);

[[nodiscard]] core::Result<std::vector<core::SwapDeviceInfo>> parse_proc_swaps(
    std::string_view content,
    std::string_view source = "/proc/swaps");

[[nodiscard]] core::Result<core::ZramDeviceInfo> parse_zram_sysfs(
    std::string_view name,
    std::string_view disksize_str,
    std::string_view comp_algo_str,
    std::string_view mm_stat_str);

[[nodiscard]] core::ZswapStatus parse_zswap_params(
    std::string_view enabled_str,
    std::string_view compressor_str,
    std::string_view max_pool_pct_str,
    std::string_view zpool_str);

}  // namespace kernex::platform
