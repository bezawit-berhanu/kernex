#pragma once

#include "kernex/platform/adapter.hpp"

namespace kernex::platform {

class WindowsPlatformAdapter final : public IPlatformAdapter {
public:
    [[nodiscard]] std::string_view adapter_name() const noexcept override {
        return "windows-status-stub";
    }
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
};

}  // namespace kernex::platform
