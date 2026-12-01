#include "kernex/platform/windows_adapter.hpp"

#include "kernex/core/clock.hpp"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace kernex::platform {

core::CapabilityReport WindowsPlatformAdapter::query_capabilities() const {
    core::CapabilityReport report;
    report.os_name = "windows";
    report.arch = "x86_64";
    report.kernel_version = "win32";
    report.service_manager = "windows-scm-planned";

#if defined(_WIN32)
    report.capabilities.push_back(core::PlatformCapability{
        "global_memory_status",
        core::CapabilityState::supported,
        "GlobalMemoryStatusEx",
        "windows",
    });
#else
    report.capabilities.push_back(core::PlatformCapability{
        "global_memory_status",
        core::CapabilityState::unsupported,
        "Not compiled on Windows",
        "windows",
    });
#endif

    report.capabilities.push_back(core::PlatformCapability{
        "psi_memory",
        core::CapabilityState::unsupported,
        "PSI is Linux-only",
        "windows",
    });
    report.capabilities.push_back(core::PlatformCapability{
        "remote_memory",
        core::CapabilityState::disabled,
        "Remote paging disabled on Windows per SRS",
        "windows",
    });

    return report;
}

core::SystemMemoryMetrics WindowsPlatformAdapter::read_system_memory() const {
    core::SystemMemoryMetrics m;
    const core::SystemClock clock;
    const std::string src = "GlobalMemoryStatusEx";

#if defined(_WIN32)
    MEMORYSTATUSEX statex{};
    statex.dwLength = sizeof(statex);
    if (::GlobalMemoryStatusEx(&statex) != 0) {
        const auto mono = clock.monotonic_now_ns();
        const std::uint64_t total = static_cast<std::uint64_t>(statex.ullTotalPhys);
        const std::uint64_t avail = static_cast<std::uint64_t>(statex.ullAvailPhys);
        const std::uint64_t used = (total >= avail) ? (total - avail) : 0;
        const double pct =
            (total > 0) ? (static_cast<double>(used) / static_cast<double>(total)) * 100.0 : 0.0;

        m.total_bytes = core::MetricValue<std::uint64_t>::make_ok(total, src, mono);
        m.available_bytes = core::MetricValue<std::uint64_t>::make_ok(avail, src, mono);
        m.used_bytes = core::MetricValue<std::uint64_t>::make_ok(used, src, mono);
        m.utilization_percent = core::MetricValue<double>::make_ok(pct, src, mono);
        return m;
    }
#endif

    m.total_bytes =
        core::MetricValue<std::uint64_t>::make_unavailable(core::StatusCode::unsupported, src);
    m.available_bytes =
        core::MetricValue<std::uint64_t>::make_unavailable(core::StatusCode::unsupported, src);
    m.used_bytes =
        core::MetricValue<std::uint64_t>::make_unavailable(core::StatusCode::unsupported, src);
    m.utilization_percent =
        core::MetricValue<double>::make_unavailable(core::StatusCode::unsupported, src);
    return m;
}

core::PsiResourceMetrics WindowsPlatformAdapter::read_psi_memory() const {
    core::PsiResourceMetrics psi;
    psi.availability = core::StatusCode::unsupported;
    psi.source = "windows-unsupported";
    return psi;
}

core::CpuMetrics WindowsPlatformAdapter::read_cpu_metrics() const {
    core::CpuMetrics cpu;
    cpu.utilization_percent = core::MetricValue<double>::make_unavailable(
        core::StatusCode::unsupported, "windows-cpu-planned");
    return cpu;
}

core::DiskIoMetrics WindowsPlatformAdapter::read_disk_io_metrics() const {
    core::DiskIoMetrics disk;
    disk.reads_completed = core::MetricValue<std::uint64_t>::make_unavailable(
        core::StatusCode::unsupported, "windows-disk-planned");
    disk.writes_completed = core::MetricValue<std::uint64_t>::make_unavailable(
        core::StatusCode::unsupported, "windows-disk-planned");
    return disk;
}

core::VmstatMetrics WindowsPlatformAdapter::read_vmstat_metrics() const {
    core::VmstatMetrics v;
    v.pswpin = core::MetricValue<std::uint64_t>::make_unavailable(
        core::StatusCode::unsupported, "windows-vmstat-unsupported");
    v.pswpout = core::MetricValue<std::uint64_t>::make_unavailable(
        core::StatusCode::unsupported, "windows-vmstat-unsupported");
    return v;
}

core::LoadAvgMetrics WindowsPlatformAdapter::read_loadavg_metrics() const {
    core::LoadAvgMetrics la;
    la.load_1m = core::MetricValue<double>::make_unavailable(
        core::StatusCode::unsupported, "windows-loadavg-unsupported");
    return la;
}

std::vector<core::ProcessMemoryInfo> WindowsPlatformAdapter::read_process_memory(
    std::size_t /*max_processes*/) const {
    return {};
}

std::vector<core::MemoryTierInfo> WindowsPlatformAdapter::discover_tiers() const {
    std::vector<core::MemoryTierInfo> tiers;
    const auto mem = read_system_memory();

    core::MemoryTierInfo ram;
    ram.kind = core::TierKind::physical_ram;
    ram.name = "Physical RAM";
    ram.is_local = true;
    if (mem.total_bytes.valid()) {
        ram.state = core::CapabilityState::supported;
        ram.capacity_bytes = mem.total_bytes.value;
        ram.available_bytes = mem.available_bytes.value;
        ram.used_bytes = mem.used_bytes.value;
    } else {
        ram.state = core::CapabilityState::unavailable;
    }
    tiers.push_back(std::move(ram));

    core::MemoryTierInfo comp;
    comp.kind = core::TierKind::local_compressed;
    comp.name = "Local Compressed Memory";
    comp.state = core::CapabilityState::unsupported;
    comp.is_local = true;
    comp.notes = "OS-managed on Windows";
    tiers.push_back(std::move(comp));

    core::MemoryTierInfo swap;
    swap.kind = core::TierKind::local_swap;
    swap.name = "Local Pagefile / Swap";
    swap.state = core::CapabilityState::unsupported;
    swap.is_local = true;
    swap.notes = "Windows pagefile inspection planned for Sprint 7";
    tiers.push_back(std::move(swap));

    core::MemoryTierInfo remote;
    remote.kind = core::TierKind::remote_memory;
    remote.name = "Remote Memory (Disabled)";
    remote.state = core::CapabilityState::disabled;
    remote.is_local = false;
    remote.notes = "Disabled on Windows per SRS";
    tiers.push_back(std::move(remote));

    return tiers;
}

}  // namespace kernex::platform
