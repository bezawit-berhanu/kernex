#include "kernex/monitor/sampler.hpp"

namespace kernex::monitor {

MonitorSampler::MonitorSampler(const platform::IPlatformAdapter& adapter,
                               const core::IClock& clock,
                               const core::MonitoringConfig& config,
                               core::Logger* logger)
    : adapter_(adapter),
      clock_(clock),
      config_(config),
      logger_(logger),
      history_(config.history_capacity) {}

core::TelemetrySnapshot MonitorSampler::sample_once(std::size_t max_processes) {
    core::TelemetrySnapshot snap;
    snap.wall_timestamp_iso8601 = clock_.wall_now_iso8601();
    snap.monotonic_ns = clock_.monotonic_now_ns();
    snap.sampling_interval_ms = config_.sampling_interval_ms;
    snap.source = std::string(adapter_.adapter_name());

    snap.memory = adapter_.read_system_memory();
    snap.psi = adapter_.read_psi_memory();
    snap.cpu = adapter_.read_cpu_metrics();
    snap.disk_io = adapter_.read_disk_io_metrics();
    snap.vmstat = adapter_.read_vmstat_metrics();
    snap.loadavg = adapter_.read_loadavg_metrics();
    snap.processes = adapter_.read_process_memory(max_processes);

    snap.valid = snap.memory.total_bytes.valid() && snap.memory.available_bytes.valid();

    ++stats_.total_samples;
    stats_.last_sample_monotonic_ns = snap.monotonic_ns;
    if (snap.valid) {
        ++stats_.valid_samples;
    } else {
        ++stats_.unavailable_samples;
    }

    history_.push(snap);

    if (logger_ != nullptr) {
        if (snap.valid) {
            logger_->info("sampler", "KX-MON-001", "Collected telemetry snapshot",
                          "source=" + snap.source);
        } else {
            logger_->warn("sampler", "KX-MON-002",
                          "Telemetry snapshot has unavailable memory metrics",
                          "source=" + snap.source);
        }
    }

    return snap;
}

}  // namespace kernex::monitor
