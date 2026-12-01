#pragma once

#include "kernex/core/clock.hpp"
#include "kernex/core/config.hpp"
#include "kernex/core/logging.hpp"
#include "kernex/core/metrics.hpp"
#include "kernex/core/result.hpp"
#include "kernex/db/database.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace kernex::db {

struct MetricHistoryRow {
    std::string wall_timestamp;
    std::uint64_t monotonic_ns{0};
    std::uint64_t sampling_interval_ms{0};
    std::string source;
    std::optional<std::uint64_t> mem_total_bytes;
    std::optional<std::uint64_t> mem_available_bytes;
    std::optional<double> mem_utilization_pct;
    std::optional<double> psi_some_avg10;
    std::optional<double> psi_full_avg10;
    std::optional<double> cpu_utilization_pct;
    std::string pressure_state;
    bool valid{false};
};

struct PeerPlaceholder {
    std::string peer_id;
    std::string endpoint;
    std::string protocol_version;
    std::string trust_status;
    std::uint64_t quota_bytes{0};
    std::string last_health_check_at;
    bool enabled{false};
    std::string created_at;
};

struct BenchmarkRecord {
    std::string run_id;
    std::string workload_id;
    std::string environment_json;
    std::string config_json;
    std::optional<double> median_latency_us;
    std::optional<double> throughput_mb_s;
    std::string status;
    std::string created_at;
};

struct ConfigBackupRecord {
    std::string backup_id;
    std::uint32_t schema_version{2};
    std::string config_json;
    std::string reason;
    std::string created_at;
};

class MetadataRepository {
public:
    explicit MetadataRepository(Database& db, const core::IClock& clock)
        : db_(db), clock_(clock) {}

    [[nodiscard]] core::Result<void> save_config(const core::MonitoringConfig& cfg);
    [[nodiscard]] core::Result<std::optional<core::MonitoringConfig>> load_config();

    [[nodiscard]] core::Result<void> upsert_peer_placeholder(const PeerPlaceholder& peer);
    [[nodiscard]] core::Result<std::vector<PeerPlaceholder>> list_peers();
    [[nodiscard]] core::Result<void> remove_peer(const std::string& peer_id);

    [[nodiscard]] core::Result<void> append_metric_sample(const MetricHistoryRow& row,
                                                          std::size_t max_retained_rows);
    [[nodiscard]] core::Result<std::vector<MetricHistoryRow>> recent_metric_samples(
        std::size_t limit);

    [[nodiscard]] core::Result<void> append_diagnostic_event(const core::LogRecord& record,
                                                             std::size_t max_retained_rows = 1000);
    [[nodiscard]] core::Result<std::vector<core::LogRecord>> recent_diagnostic_events(
        std::size_t limit);

    [[nodiscard]] core::Result<void> save_benchmark_record(const BenchmarkRecord& rec);
    [[nodiscard]] core::Result<std::vector<BenchmarkRecord>> list_benchmark_records(
        std::size_t limit);

    [[nodiscard]] core::Result<void> save_config_backup(const ConfigBackupRecord& backup);
    [[nodiscard]] core::Result<std::vector<ConfigBackupRecord>> list_config_backups(
        std::size_t limit);
    [[nodiscard]] core::Result<std::optional<ConfigBackupRecord>> load_config_backup(
        const std::string& backup_id);

private:
    Database& db_;
    const core::IClock& clock_;
};

}  // namespace kernex::db
