#pragma once

#include "kernex/core/result.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace kernex::core {

struct SystemMemoryMetrics {
    MetricValue<std::uint64_t> total_bytes;
    MetricValue<std::uint64_t> available_bytes;
    MetricValue<std::uint64_t> used_bytes;
    MetricValue<std::uint64_t> free_bytes;
    MetricValue<std::uint64_t> cached_bytes;
    MetricValue<std::uint64_t> buffers_bytes;
    MetricValue<std::uint64_t> dirty_bytes;
    MetricValue<std::uint64_t> writeback_bytes;
    MetricValue<std::uint64_t> anon_pages_bytes;
    MetricValue<std::uint64_t> shmem_bytes;
    MetricValue<std::uint64_t> swap_total_bytes;
    MetricValue<std::uint64_t> swap_free_bytes;
    MetricValue<double> utilization_percent;
};

struct PsiResourceMetrics {
    StatusCode availability{StatusCode::unavailable};
    std::string source;
    MetricValue<double> some_avg10;
    MetricValue<double> some_avg60;
    MetricValue<double> some_avg300;
    MetricValue<std::uint64_t> some_total_us;
    MetricValue<double> full_avg10;
    MetricValue<double> full_avg60;
    MetricValue<double> full_avg300;
    MetricValue<std::uint64_t> full_total_us;
};

struct CpuMetrics {
    MetricValue<double> utilization_percent;
    MetricValue<double> user_percent;
    MetricValue<double> system_percent;
    MetricValue<double> iowait_percent;
    MetricValue<std::uint32_t> core_count;
};

struct DiskIoMetrics {
    MetricValue<std::uint64_t> reads_completed;
    MetricValue<std::uint64_t> writes_completed;
    MetricValue<std::uint64_t> sectors_read;
    MetricValue<std::uint64_t> sectors_written;
    MetricValue<std::uint64_t> io_in_progress;
    MetricValue<std::uint64_t> io_time_ms;
};

struct VmstatMetrics {
    MetricValue<std::uint64_t> pswpin;
    MetricValue<std::uint64_t> pswpout;
    MetricValue<std::uint64_t> pgfault;
    MetricValue<std::uint64_t> pgmajfault;
};

struct LoadAvgMetrics {
    MetricValue<double> load_1m;
    MetricValue<double> load_5m;
    MetricValue<double> load_15m;
    MetricValue<std::uint32_t> runnable_threads;
    MetricValue<std::uint32_t> total_threads;
};

struct ProcessMemoryInfo {
    std::int32_t pid{0};
    std::string name;
    MetricValue<std::uint64_t> rss_bytes;
    MetricValue<std::uint64_t> vm_size_bytes;
    MetricValue<std::uint64_t> swap_bytes;
    StatusCode access_status{StatusCode::unavailable};
};

struct TelemetrySnapshot {
    std::string wall_timestamp_iso8601;
    std::uint64_t monotonic_ns{0};
    std::uint64_t sampling_interval_ms{0};
    std::string source;
    bool valid{false};

    SystemMemoryMetrics memory;
    PsiResourceMetrics psi;
    CpuMetrics cpu;
    DiskIoMetrics disk_io;
    VmstatMetrics vmstat;
    LoadAvgMetrics loadavg;
    std::vector<ProcessMemoryInfo> processes;
};

class IMemoryMetricsProvider {
public:
    virtual ~IMemoryMetricsProvider() = default;
    [[nodiscard]] virtual SystemMemoryMetrics read_system_memory() const = 0;
    [[nodiscard]] virtual PsiResourceMetrics read_psi_memory() const = 0;
    [[nodiscard]] virtual CpuMetrics read_cpu_metrics() const = 0;
    [[nodiscard]] virtual DiskIoMetrics read_disk_io_metrics() const = 0;
    [[nodiscard]] virtual VmstatMetrics read_vmstat_metrics() const = 0;
    [[nodiscard]] virtual LoadAvgMetrics read_loadavg_metrics() const = 0;
    [[nodiscard]] virtual std::vector<ProcessMemoryInfo> read_process_memory(
        std::size_t max_processes) const = 0;
};

}  // namespace kernex::core
