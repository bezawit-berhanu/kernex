#pragma once

#include "kernex/platform/adapter.hpp"
#include "kernex/platform/linux_proc_parser.hpp"

#include <mutex>
#include <optional>
#include <string>

namespace kernex::platform {

class LinuxPlatformAdapter final : public IPlatformAdapter {
public:
    explicit LinuxPlatformAdapter(std::string proc_root = "/proc",
                                  std::string sys_root = "/sys");

    [[nodiscard]] std::string_view adapter_name() const noexcept override { return "linux-procfs"; }
    [[nodiscard]] core::CapabilityReport query_capabilities() const override;
    [[nodiscard]] core::SystemMemoryMetrics read_system_memory() const override;
    [[nodiscard]] core::PsiResourceMetrics read_psi_memory() const override;
    [[nodiscard]] core::CpuMetrics read_cpu_metrics() const override;
    [[nodiscard]] core::DiskIoMetrics read_disk_io_metrics() const override;
    [[nodiscard]] core::VmstatMetrics read_vmstat_metrics() const override;
    [[nodiscard]] core::LoadAvgMetrics read_loadavg_metrics() const override;
    [[nodiscard]] std::vector<core::ProcessMemoryInfo> read_process_memory(
        std::size_t max_processes) const override;
    [[nodiscard]] std::vector<core::MemoryTierInfo> discover_tiers() const override;

    [[nodiscard]] core::Result<std::vector<core::SwapDeviceInfo>> read_swap_devices() const;
    [[nodiscard]] std::vector<core::ZramDeviceInfo> read_zram_devices() const;
    [[nodiscard]] core::ZswapStatus read_zswap_status() const;

private:
    std::string proc_root_;
    std::string sys_root_;
    mutable std::mutex cpu_mutex_;
    mutable std::optional<RawCpuTimes> prev_cpu_;
};

}  // namespace kernex::platform
