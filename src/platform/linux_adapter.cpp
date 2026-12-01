#include "kernex/platform/linux_adapter.hpp"

#include "kernex/core/clock.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#if defined(__linux__)
#include <sys/utsname.h>
#endif

namespace kernex::platform {

namespace {

enum class ReadFileStatus {
    ok,
    not_found,
    permission_denied,
    io_error
};

struct ReadFileResult {
    ReadFileStatus status{ReadFileStatus::io_error};
    std::string content;
};

ReadFileResult read_text_file(const std::string& path) {
    std::ifstream file(path, std::ios::in | std::ios::binary);
    if (!file.is_open()) {
        if (errno == EACCES || errno == EPERM) {
            return {ReadFileStatus::permission_denied, {}};
        }
        if (errno == ENOENT) {
            return {ReadFileStatus::not_found, {}};
        }
        return {ReadFileStatus::io_error, {}};
    }
    std::ostringstream oss;
    oss << file.rdbuf();
    return {ReadFileStatus::ok, oss.str()};
}

core::StatusCode map_read_status(ReadFileStatus st) {
    switch (st) {
        case ReadFileStatus::ok:
            return core::StatusCode::ok;
        case ReadFileStatus::not_found:
            return core::StatusCode::unavailable;
        case ReadFileStatus::permission_denied:
            return core::StatusCode::permission_denied;
        case ReadFileStatus::io_error:
            return core::StatusCode::io_error;
    }
    return core::StatusCode::unavailable;
}

}  // namespace

LinuxPlatformAdapter::LinuxPlatformAdapter(std::string proc_root, std::string sys_root)
    : proc_root_(std::move(proc_root)), sys_root_(std::move(sys_root)) {}

core::CapabilityReport LinuxPlatformAdapter::query_capabilities() const {
    core::CapabilityReport report;
    report.os_name = "linux";
#if defined(__x86_64__)
    report.arch = "x86_64";
#elif defined(__aarch64__)
    report.arch = "arm64";
#else
    report.arch = "unknown";
#endif

#if defined(__linux__)
    struct utsname uts {};
    if (::uname(&uts) == 0) {
        report.kernel_version = uts.release;
    } else {
        report.kernel_version = "unknown";
    }
#else
    report.kernel_version = "unavailable";
#endif

    std::error_code ec;
    if (std::filesystem::exists("/run/systemd/system", ec)) {
        report.service_manager = "systemd";
    } else {
        report.service_manager = "unknown";
    }

    const auto mem_res = read_text_file(proc_root_ + "/meminfo");
    report.capabilities.push_back(core::PlatformCapability{
        "proc_meminfo",
        mem_res.status == ReadFileStatus::ok ? core::CapabilityState::supported
                                             : core::CapabilityState::unavailable,
        proc_root_ + "/meminfo",
        "linux",
    });

    const auto psi_res = read_text_file(proc_root_ + "/pressure/memory");
    core::CapabilityState psi_state = core::CapabilityState::unsupported;
    if (psi_res.status == ReadFileStatus::ok) {
        psi_state = core::CapabilityState::supported;
    } else if (psi_res.status == ReadFileStatus::permission_denied) {
        psi_state = core::CapabilityState::permission_denied;
    }
    report.capabilities.push_back(core::PlatformCapability{
        "psi_memory",
        psi_state,
        proc_root_ + "/pressure/memory",
        "linux",
    });

    const auto stat_res = read_text_file(proc_root_ + "/stat");
    report.capabilities.push_back(core::PlatformCapability{
        "proc_stat_cpu",
        stat_res.status == ReadFileStatus::ok ? core::CapabilityState::supported
                                              : core::CapabilityState::unavailable,
        proc_root_ + "/stat",
        "linux",
    });

    const auto disk_res = read_text_file(proc_root_ + "/diskstats");
    report.capabilities.push_back(core::PlatformCapability{
        "proc_diskstats",
        disk_res.status == ReadFileStatus::ok ? core::CapabilityState::supported
                                              : core::CapabilityState::unavailable,
        proc_root_ + "/diskstats",
        "linux",
    });

    const auto swaps_res = read_text_file(proc_root_ + "/swaps");
    report.capabilities.push_back(core::PlatformCapability{
        "proc_swaps",
        swaps_res.status == ReadFileStatus::ok ? core::CapabilityState::supported
                                               : core::CapabilityState::unavailable,
        proc_root_ + "/swaps",
        "linux",
    });

    const auto zram_devs = read_zram_devices();
    report.capabilities.push_back(core::PlatformCapability{
        "zram",
        zram_devs.empty() ? core::CapabilityState::unavailable : core::CapabilityState::supported,
        sys_root_ + "/block/zram*",
        "linux",
    });

    const auto zswap_st = read_zswap_status();
    report.capabilities.push_back(core::PlatformCapability{
        "zswap",
        zswap_st.availability == core::StatusCode::ok
            ? (zswap_st.enabled ? core::CapabilityState::supported : core::CapabilityState::disabled)
            : core::CapabilityState::unsupported,
        sys_root_ + "/module/zswap/parameters",
        "linux",
    });

    report.capabilities.push_back(core::PlatformCapability{
        "remote_memory",
        core::CapabilityState::disabled,
        "Planned for Sprint 4+ (synthetic data plane)",
        "linux",
    });

    return report;
}

core::SystemMemoryMetrics LinuxPlatformAdapter::read_system_memory() const {
    const core::SystemClock clock;
    const std::string path = proc_root_ + "/meminfo";
    const auto res = read_text_file(path);
    if (res.status != ReadFileStatus::ok) {
        core::SystemMemoryMetrics m;
        const auto code = map_read_status(res.status);
        m.total_bytes = core::MetricValue<std::uint64_t>::make_unavailable(code, path);
        m.available_bytes = core::MetricValue<std::uint64_t>::make_unavailable(code, path);
        m.used_bytes = core::MetricValue<std::uint64_t>::make_unavailable(code, path);
        m.utilization_percent = core::MetricValue<double>::make_unavailable(code, path);
        return m;
    }
    return parse_proc_meminfo(res.content, clock.monotonic_now_ns(), path);
}

core::PsiResourceMetrics LinuxPlatformAdapter::read_psi_memory() const {
    const core::SystemClock clock;
    const std::string path = proc_root_ + "/pressure/memory";
    const auto res = read_text_file(path);
    if (res.status != ReadFileStatus::ok) {
        core::PsiResourceMetrics psi;
        psi.source = path;
        psi.availability =
            (res.status == ReadFileStatus::not_found) ? core::StatusCode::unsupported
                                                      : map_read_status(res.status);
        return psi;
    }
    return parse_proc_psi_memory(res.content, clock.monotonic_now_ns(), path);
}

core::CpuMetrics LinuxPlatformAdapter::read_cpu_metrics() const {
    const core::SystemClock clock;
    const std::string path = proc_root_ + "/stat";
    const auto res = read_text_file(path);
    if (res.status != ReadFileStatus::ok) {
        core::CpuMetrics cpu;
        const auto code = map_read_status(res.status);
        cpu.utilization_percent = core::MetricValue<double>::make_unavailable(code, path);
        return cpu;
    }

    const auto parsed = parse_proc_stat_cpu(res.content, path);
    if (!parsed) {
        core::CpuMetrics cpu;
        cpu.utilization_percent =
            core::MetricValue<double>::make_unavailable(parsed.status(), path);
        return cpu;
    }

    std::lock_guard<std::mutex> lock(cpu_mutex_);
    if (!prev_cpu_.has_value()) {
        prev_cpu_ = parsed.value();
        core::CpuMetrics initial;
        initial.core_count = core::MetricValue<std::uint32_t>::make_ok(
            parsed.value().core_count, path, clock.monotonic_now_ns());
        initial.utilization_percent =
            core::MetricValue<double>::make_unavailable(core::StatusCode::unavailable, path);
        return initial;
    }

    const auto delta = compute_cpu_delta(*prev_cpu_, parsed.value(), clock.monotonic_now_ns(), path);
    prev_cpu_ = parsed.value();
    return delta;
}

core::DiskIoMetrics LinuxPlatformAdapter::read_disk_io_metrics() const {
    const core::SystemClock clock;
    const std::string path = proc_root_ + "/diskstats";
    const auto res = read_text_file(path);
    if (res.status != ReadFileStatus::ok) {
        core::DiskIoMetrics d;
        const auto code = map_read_status(res.status);
        d.reads_completed = core::MetricValue<std::uint64_t>::make_unavailable(code, path);
        d.writes_completed = core::MetricValue<std::uint64_t>::make_unavailable(code, path);
        return d;
    }
    return parse_proc_diskstats(res.content, clock.monotonic_now_ns(), path);
}

core::VmstatMetrics LinuxPlatformAdapter::read_vmstat_metrics() const {
    const core::SystemClock clock;
    const std::string path = proc_root_ + "/vmstat";
    const auto res = read_text_file(path);
    if (res.status != ReadFileStatus::ok) {
        core::VmstatMetrics v;
        const auto code = map_read_status(res.status);
        v.pswpin = core::MetricValue<std::uint64_t>::make_unavailable(code, path);
        v.pswpout = core::MetricValue<std::uint64_t>::make_unavailable(code, path);
        v.pgfault = core::MetricValue<std::uint64_t>::make_unavailable(code, path);
        v.pgmajfault = core::MetricValue<std::uint64_t>::make_unavailable(code, path);
        return v;
    }
    return parse_proc_vmstat(res.content, clock.monotonic_now_ns(), path);
}

core::LoadAvgMetrics LinuxPlatformAdapter::read_loadavg_metrics() const {
    const core::SystemClock clock;
    const std::string path = proc_root_ + "/loadavg";
    const auto res = read_text_file(path);
    if (res.status != ReadFileStatus::ok) {
        core::LoadAvgMetrics la;
        const auto code = map_read_status(res.status);
        la.load_1m = core::MetricValue<double>::make_unavailable(code, path);
        return la;
    }
    return parse_proc_loadavg(res.content, clock.monotonic_now_ns(), path);
}

std::vector<core::ProcessMemoryInfo> LinuxPlatformAdapter::read_process_memory(
    std::size_t max_processes) const {
    const core::SystemClock clock;
    std::vector<core::ProcessMemoryInfo> procs;
    std::error_code ec;
    if (!std::filesystem::exists(proc_root_, ec)) {
        return procs;
    }

    for (const auto& entry : std::filesystem::directory_iterator(proc_root_, ec)) {
        if (!entry.is_directory(ec)) {
            continue;
        }
        const std::string fname = entry.path().filename().string();
        if (fname.empty() || !std::all_of(fname.begin(), fname.end(), [](unsigned char c) {
                return c >= '0' && c <= '9';
            })) {
            continue;
        }
        const std::int32_t pid = std::atoi(fname.c_str());
        if (pid <= 0) {
            continue;
        }

        const std::string status_path = entry.path().string() + "/status";
        const auto res = read_text_file(status_path);
        if (res.status != ReadFileStatus::ok) {
            core::ProcessMemoryInfo p;
            p.pid = pid;
            p.access_status = map_read_status(res.status);
            procs.push_back(std::move(p));
            continue;
        }

        procs.push_back(parse_proc_pid_status(pid, res.content, clock.monotonic_now_ns()));
    }

    std::sort(procs.begin(), procs.end(),
              [](const core::ProcessMemoryInfo& a, const core::ProcessMemoryInfo& b) {
                  const std::uint64_t ar = a.rss_bytes.valid() ? a.rss_bytes.value : 0;
                  const std::uint64_t br = b.rss_bytes.valid() ? b.rss_bytes.value : 0;
                  return ar > br;
              });

    if (procs.size() > max_processes) {
        procs.resize(max_processes);
    }
    return procs;
}

core::Result<std::vector<core::SwapDeviceInfo>> LinuxPlatformAdapter::read_swap_devices() const {
    const std::string path = proc_root_ + "/swaps";
    const auto res = read_text_file(path);
    if (res.status != ReadFileStatus::ok) {
        return core::Result<std::vector<core::SwapDeviceInfo>>::err(
            map_read_status(res.status), "unable to read /proc/swaps", path);
    }
    return parse_proc_swaps(res.content, path);
}

std::vector<core::ZramDeviceInfo> LinuxPlatformAdapter::read_zram_devices() const {
    std::vector<core::ZramDeviceInfo> out;
    const std::string block_dir = sys_root_ + "/block";
    std::error_code ec;
    if (!std::filesystem::exists(block_dir, ec)) {
        return out;
    }
    for (const auto& entry : std::filesystem::directory_iterator(block_dir, ec)) {
        const std::string name = entry.path().filename().string();
        if (name.rfind("zram", 0) != 0) {
            continue;
        }
        const auto ds = read_text_file(entry.path().string() + "/disksize");
        if (ds.status != ReadFileStatus::ok) {
            continue;
        }
        const auto algo = read_text_file(entry.path().string() + "/comp_algorithm");
        const auto mm = read_text_file(entry.path().string() + "/mm_stat");
        auto parsed = parse_zram_sysfs(name, ds.content, algo.content, mm.content);
        if (parsed) {
            out.push_back(std::move(parsed.value()));
        }
    }
    std::sort(out.begin(), out.end(),
              [](const core::ZramDeviceInfo& a, const core::ZramDeviceInfo& b) {
                  return a.name < b.name;
              });
    return out;
}

core::ZswapStatus LinuxPlatformAdapter::read_zswap_status() const {
    const std::string base = sys_root_ + "/module/zswap/parameters";
    const auto en = read_text_file(base + "/enabled");
    if (en.status != ReadFileStatus::ok) {
        core::ZswapStatus st;
        st.availability =
            (en.status == ReadFileStatus::not_found) ? core::StatusCode::unsupported
                                                     : map_read_status(en.status);
        return st;
    }
    const auto comp = read_text_file(base + "/compressor");
    const auto pool = read_text_file(base + "/max_pool_percent");
    const auto zpool = read_text_file(base + "/zpool");
    return parse_zswap_params(en.content, comp.content, pool.content, zpool.content);
}

std::vector<core::MemoryTierInfo> LinuxPlatformAdapter::discover_tiers() const {
    std::vector<core::MemoryTierInfo> tiers;
    const auto mem = read_system_memory();

    core::MemoryTierInfo ram;
    ram.kind = core::TierKind::physical_ram;
    ram.name = "Physical RAM";
    ram.is_local = true;
    if (mem.total_bytes.valid() && mem.available_bytes.valid()) {
        ram.state = core::CapabilityState::supported;
        ram.capacity_bytes = mem.total_bytes.value;
        ram.available_bytes = mem.available_bytes.value;
        ram.used_bytes = mem.used_bytes.valid() ? mem.used_bytes.value : 0;
    } else {
        ram.state = core::CapabilityState::unavailable;
        ram.notes = "Unable to read /proc/meminfo";
    }
    tiers.push_back(std::move(ram));

    const auto zram_devs = read_zram_devices();
    const auto zswap_st = read_zswap_status();
    core::MemoryTierInfo comp;
    comp.kind = core::TierKind::local_compressed;
    comp.name = "Local Compressed Memory (zram/zswap)";
    comp.is_local = true;
    if (!zram_devs.empty()) {
        comp.state = core::CapabilityState::supported;
        for (const auto& z : zram_devs) {
            comp.capacity_bytes += z.disksize_bytes;
            comp.used_bytes += z.compr_data_bytes;
        }
        comp.available_bytes =
            (comp.capacity_bytes >= comp.used_bytes) ? (comp.capacity_bytes - comp.used_bytes) : 0;
        comp.notes = "zram=" + std::to_string(zram_devs.size()) + " device(s)";
    } else if (zswap_st.availability == core::StatusCode::ok && zswap_st.enabled) {
        comp.state = core::CapabilityState::supported;
        comp.notes = "zswap enabled (compressor=" + zswap_st.compressor + ")";
    } else if (zswap_st.availability == core::StatusCode::ok && !zswap_st.enabled) {
        comp.state = core::CapabilityState::disabled;
        comp.notes = "zswap present but disabled";
    } else {
        comp.state = core::CapabilityState::unsupported;
        comp.notes = "Neither zram nor zswap detected";
    }
    tiers.push_back(std::move(comp));

    core::MemoryTierInfo swap;
    swap.kind = core::TierKind::local_swap;
    swap.name = "Local Swap";
    swap.is_local = true;
    const auto swaps_res = read_swap_devices();
    if (swaps_res && !swaps_res.value().empty()) {
        swap.state = core::CapabilityState::supported;
        for (const auto& s : swaps_res.value()) {
            swap.capacity_bytes += s.size_bytes;
            swap.used_bytes += s.used_bytes;
        }
        swap.available_bytes =
            (swap.capacity_bytes >= swap.used_bytes) ? (swap.capacity_bytes - swap.used_bytes) : 0;
        swap.notes = std::to_string(swaps_res.value().size()) + " swap device(s)";
    } else if (mem.swap_total_bytes.valid() && mem.swap_total_bytes.value > 0) {
        swap.state = core::CapabilityState::supported;
        swap.capacity_bytes = mem.swap_total_bytes.value;
        swap.available_bytes = mem.swap_free_bytes.valid() ? mem.swap_free_bytes.value : 0;
        swap.used_bytes = (swap.capacity_bytes >= swap.available_bytes)
                              ? (swap.capacity_bytes - swap.available_bytes)
                              : 0;
    } else {
        swap.state = core::CapabilityState::unavailable;
        swap.notes = "No active swap devices";
    }
    tiers.push_back(std::move(swap));

    core::MemoryTierInfo remote;
    remote.kind = core::TierKind::remote_memory;
    remote.name = "Remote Memory (Experimental)";
    remote.state = core::CapabilityState::disabled;
    remote.is_local = false;
    remote.notes = "Disabled by default; never counted as physical RAM";
    tiers.push_back(std::move(remote));

    return tiers;
}

}  // namespace kernex::platform
