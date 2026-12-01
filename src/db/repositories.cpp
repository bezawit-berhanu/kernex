#include "kernex/db/repositories.hpp"

#include <sqlite3.h>

#include <string>

namespace kernex::db {

namespace {

inline sqlite3_destructor_type sqlite_transient() noexcept {
    return reinterpret_cast<sqlite3_destructor_type>(-1);
}

void bind_optional_u64(sqlite3_stmt* stmt, int idx, const std::optional<std::uint64_t>& val) {
    if (val.has_value()) {
        sqlite3_bind_int64(stmt, idx, static_cast<sqlite3_int64>(*val));
    } else {
        sqlite3_bind_null(stmt, idx);
    }
}

void bind_optional_double(sqlite3_stmt* stmt, int idx, const std::optional<double>& val) {
    if (val.has_value()) {
        sqlite3_bind_double(stmt, idx, *val);
    } else {
        sqlite3_bind_null(stmt, idx);
    }
}

std::optional<std::uint64_t> col_optional_u64(sqlite3_stmt* stmt, int idx) {
    if (sqlite3_column_type(stmt, idx) == SQLITE_NULL) {
        return std::nullopt;
    }
    return static_cast<std::uint64_t>(sqlite3_column_int64(stmt, idx));
}

std::optional<double> col_optional_double(sqlite3_stmt* stmt, int idx) {
    if (sqlite3_column_type(stmt, idx) == SQLITE_NULL) {
        return std::nullopt;
    }
    return sqlite3_column_double(stmt, idx);
}

std::string col_text(sqlite3_stmt* stmt, int idx) {
    const unsigned char* txt = sqlite3_column_text(stmt, idx);
    return txt ? reinterpret_cast<const char*>(txt) : std::string{};
}

}  // namespace

core::Result<void> MetadataRepository::save_config(const core::MonitoringConfig& cfg) {
    auto val_res = cfg.validate();
    if (!val_res) {
        return val_res;
    }

    return db_.in_transaction([&](sqlite3* handle) -> core::Result<void> {
        const char* sql = R"SQL(
INSERT INTO configuration (
    id, schema_version, sampling_interval_ms, history_capacity, stale_threshold_ms,
    psi_elevated_some_avg10, psi_high_some_avg10, psi_critical_full_avg10,
    util_elevated_pct, util_high_pct, util_critical_pct,
    sustained_window_samples, policy_profile,
    max_local_memory_budget_mb, max_remote_memory_budget_mb,
    retention_metric_rows, retention_event_rows,
    enable_local_compression, enable_remote_memory, enable_diagnostics_export,
    updated_at
) VALUES (1, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
ON CONFLICT(id) DO UPDATE SET
    schema_version = excluded.schema_version,
    sampling_interval_ms = excluded.sampling_interval_ms,
    history_capacity = excluded.history_capacity,
    stale_threshold_ms = excluded.stale_threshold_ms,
    psi_elevated_some_avg10 = excluded.psi_elevated_some_avg10,
    psi_high_some_avg10 = excluded.psi_high_some_avg10,
    psi_critical_full_avg10 = excluded.psi_critical_full_avg10,
    util_elevated_pct = excluded.util_elevated_pct,
    util_high_pct = excluded.util_high_pct,
    util_critical_pct = excluded.util_critical_pct,
    sustained_window_samples = excluded.sustained_window_samples,
    policy_profile = excluded.policy_profile,
    max_local_memory_budget_mb = excluded.max_local_memory_budget_mb,
    max_remote_memory_budget_mb = excluded.max_remote_memory_budget_mb,
    retention_metric_rows = excluded.retention_metric_rows,
    retention_event_rows = excluded.retention_event_rows,
    enable_local_compression = excluded.enable_local_compression,
    enable_remote_memory = excluded.enable_remote_memory,
    enable_diagnostics_export = excluded.enable_diagnostics_export,
    updated_at = excluded.updated_at;
)SQL";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(handle, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        const std::string now = clock_.wall_now_iso8601();
        sqlite3_bind_int(stmt, 1, static_cast<int>(cfg.schema_version));
        sqlite3_bind_int64(stmt, 2, static_cast<sqlite3_int64>(cfg.sampling_interval_ms));
        sqlite3_bind_int64(stmt, 3, static_cast<sqlite3_int64>(cfg.history_capacity));
        sqlite3_bind_int64(stmt, 4, static_cast<sqlite3_int64>(cfg.stale_threshold_ms));
        sqlite3_bind_double(stmt, 5, cfg.psi_elevated_some_avg10);
        sqlite3_bind_double(stmt, 6, cfg.psi_high_some_avg10);
        sqlite3_bind_double(stmt, 7, cfg.psi_critical_full_avg10);
        sqlite3_bind_double(stmt, 8, cfg.util_elevated_pct);
        sqlite3_bind_double(stmt, 9, cfg.util_high_pct);
        sqlite3_bind_double(stmt, 10, cfg.util_critical_pct);
        sqlite3_bind_int64(stmt, 11, static_cast<sqlite3_int64>(cfg.sustained_window_samples));
        sqlite3_bind_text(stmt, 12, cfg.policy_profile.c_str(),
                          static_cast<int>(cfg.policy_profile.size()), sqlite_transient());
        sqlite3_bind_int64(stmt, 13, static_cast<sqlite3_int64>(cfg.max_local_memory_budget_mb));
        sqlite3_bind_int64(stmt, 14, static_cast<sqlite3_int64>(cfg.max_remote_memory_budget_mb));
        sqlite3_bind_int64(stmt, 15, static_cast<sqlite3_int64>(cfg.retention_metric_rows));
        sqlite3_bind_int64(stmt, 16, static_cast<sqlite3_int64>(cfg.retention_event_rows));
        sqlite3_bind_int(stmt, 17, cfg.enable_local_compression ? 1 : 0);
        sqlite3_bind_int(stmt, 18, cfg.enable_remote_memory ? 1 : 0);
        sqlite3_bind_int(stmt, 19, cfg.enable_diagnostics_export ? 1 : 0);
        sqlite3_bind_text(stmt, 20, now.c_str(), static_cast<int>(now.size()), sqlite_transient());

        const int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc != SQLITE_DONE) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        return core::Result<void>::ok();
    });
}

core::Result<std::optional<core::MonitoringConfig>> MetadataRepository::load_config() {
    if (!db_.is_open()) {
        return core::Result<std::optional<core::MonitoringConfig>>::err(
            core::StatusCode::unavailable, "database is not open", "db");
    }

    const char* sql =
        "SELECT schema_version, sampling_interval_ms, history_capacity, stale_threshold_ms, "
        "psi_elevated_some_avg10, psi_high_some_avg10, psi_critical_full_avg10, "
        "util_elevated_pct, util_high_pct, util_critical_pct, "
        "sustained_window_samples, policy_profile, "
        "max_local_memory_budget_mb, max_remote_memory_budget_mb, "
        "retention_metric_rows, retention_event_rows, "
        "enable_local_compression, enable_remote_memory, enable_diagnostics_export "
        "FROM configuration WHERE id = 1;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw_handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return core::Result<std::optional<core::MonitoringConfig>>::err(
            core::StatusCode::io_error, sqlite3_errmsg(db_.raw_handle()), "db");
    }

    const int rc = sqlite3_step(stmt);
    if (rc == SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return core::Result<std::optional<core::MonitoringConfig>>::ok(std::nullopt);
    }
    if (rc != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        return core::Result<std::optional<core::MonitoringConfig>>::err(
            core::StatusCode::io_error, sqlite3_errmsg(db_.raw_handle()), "db");
    }

    core::MonitoringConfig cfg;
    cfg.schema_version = static_cast<std::uint32_t>(sqlite3_column_int(stmt, 0));
    cfg.sampling_interval_ms = static_cast<std::uint64_t>(sqlite3_column_int64(stmt, 1));
    cfg.history_capacity = static_cast<std::size_t>(sqlite3_column_int64(stmt, 2));
    cfg.stale_threshold_ms = static_cast<std::uint64_t>(sqlite3_column_int64(stmt, 3));
    cfg.psi_elevated_some_avg10 = sqlite3_column_double(stmt, 4);
    cfg.psi_high_some_avg10 = sqlite3_column_double(stmt, 5);
    cfg.psi_critical_full_avg10 = sqlite3_column_double(stmt, 6);
    cfg.util_elevated_pct = sqlite3_column_double(stmt, 7);
    cfg.util_high_pct = sqlite3_column_double(stmt, 8);
    cfg.util_critical_pct = sqlite3_column_double(stmt, 9);
    cfg.sustained_window_samples = static_cast<std::size_t>(sqlite3_column_int64(stmt, 10));
    cfg.policy_profile = col_text(stmt, 11);
    cfg.max_local_memory_budget_mb = static_cast<std::uint64_t>(sqlite3_column_int64(stmt, 12));
    cfg.max_remote_memory_budget_mb = static_cast<std::uint64_t>(sqlite3_column_int64(stmt, 13));
    cfg.retention_metric_rows = static_cast<std::size_t>(sqlite3_column_int64(stmt, 14));
    cfg.retention_event_rows = static_cast<std::size_t>(sqlite3_column_int64(stmt, 15));
    cfg.enable_local_compression = sqlite3_column_int(stmt, 16) != 0;
    cfg.enable_remote_memory = sqlite3_column_int(stmt, 17) != 0;
    cfg.enable_diagnostics_export = sqlite3_column_int(stmt, 18) != 0;
    cfg.db_path = db_.path();
    sqlite3_finalize(stmt);

    return core::Result<std::optional<core::MonitoringConfig>>::ok(cfg);
}

core::Result<void> MetadataRepository::upsert_peer_placeholder(const PeerPlaceholder& peer) {
    if (peer.peer_id.empty() || peer.endpoint.empty()) {
        return core::Result<void>::err(core::StatusCode::invalid_argument,
                                       "peer_id and endpoint must not be empty", "db");
    }
    return db_.in_transaction([&](sqlite3* handle) -> core::Result<void> {
        const char* sql = R"SQL(
INSERT INTO peers (
    peer_id, endpoint, protocol_version, trust_status, quota_bytes,
    last_health_check_at, enabled, created_at
) VALUES (?, ?, ?, ?, ?, ?, ?, ?)
ON CONFLICT(peer_id) DO UPDATE SET
    endpoint = excluded.endpoint,
    protocol_version = excluded.protocol_version,
    trust_status = excluded.trust_status,
    quota_bytes = excluded.quota_bytes,
    last_health_check_at = excluded.last_health_check_at,
    enabled = excluded.enabled;
)SQL";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(handle, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        const std::string created =
            peer.created_at.empty() ? clock_.wall_now_iso8601() : peer.created_at;
        sqlite3_bind_text(stmt, 1, peer.peer_id.c_str(), static_cast<int>(peer.peer_id.size()),
                          sqlite_transient());
        sqlite3_bind_text(stmt, 2, peer.endpoint.c_str(), static_cast<int>(peer.endpoint.size()),
                          sqlite_transient());
        sqlite3_bind_text(stmt, 3, peer.protocol_version.c_str(),
                          static_cast<int>(peer.protocol_version.size()), sqlite_transient());
        sqlite3_bind_text(stmt, 4, peer.trust_status.c_str(),
                          static_cast<int>(peer.trust_status.size()), sqlite_transient());
        sqlite3_bind_int64(stmt, 5, static_cast<sqlite3_int64>(peer.quota_bytes));
        sqlite3_bind_text(stmt, 6, peer.last_health_check_at.c_str(),
                          static_cast<int>(peer.last_health_check_at.size()), sqlite_transient());
        sqlite3_bind_int(stmt, 7, peer.enabled ? 1 : 0);
        sqlite3_bind_text(stmt, 8, created.c_str(), static_cast<int>(created.size()),
                          sqlite_transient());

        const int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc != SQLITE_DONE) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        return core::Result<void>::ok();
    });
}

core::Result<std::vector<PeerPlaceholder>> MetadataRepository::list_peers() {
    if (!db_.is_open()) {
        return core::Result<std::vector<PeerPlaceholder>>::err(core::StatusCode::unavailable,
                                                               "database is not open", "db");
    }
    const char* sql =
        "SELECT peer_id, endpoint, protocol_version, trust_status, quota_bytes, "
        "last_health_check_at, enabled, created_at FROM peers ORDER BY peer_id ASC;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw_handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return core::Result<std::vector<PeerPlaceholder>>::err(
            core::StatusCode::io_error, sqlite3_errmsg(db_.raw_handle()), "db");
    }
    std::vector<PeerPlaceholder> out;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        PeerPlaceholder p;
        p.peer_id = col_text(stmt, 0);
        p.endpoint = col_text(stmt, 1);
        p.protocol_version = col_text(stmt, 2);
        p.trust_status = col_text(stmt, 3);
        p.quota_bytes = static_cast<std::uint64_t>(sqlite3_column_int64(stmt, 4));
        p.last_health_check_at = col_text(stmt, 5);
        p.enabled = sqlite3_column_int(stmt, 6) != 0;
        p.created_at = col_text(stmt, 7);
        out.push_back(std::move(p));
    }
    sqlite3_finalize(stmt);
    return core::Result<std::vector<PeerPlaceholder>>::ok(std::move(out));
}

core::Result<void> MetadataRepository::remove_peer(const std::string& peer_id) {
    return db_.in_transaction([&](sqlite3* handle) -> core::Result<void> {
        sqlite3_stmt* stmt = nullptr;
        const char* sql = "DELETE FROM peers WHERE peer_id = ?;";
        if (sqlite3_prepare_v2(handle, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        sqlite3_bind_text(stmt, 1, peer_id.c_str(), static_cast<int>(peer_id.size()),
                          sqlite_transient());
        const int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc != SQLITE_DONE) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        return core::Result<void>::ok();
    });
}

core::Result<void> MetadataRepository::append_metric_sample(const MetricHistoryRow& row,
                                                            std::size_t max_retained_rows) {
    return db_.in_transaction([&](sqlite3* handle) -> core::Result<void> {
        const char* insert_sql = R"SQL(
INSERT INTO metric_history (
    wall_timestamp, monotonic_ns, sampling_interval_ms, source,
    mem_total_bytes, mem_available_bytes, mem_utilization_pct,
    psi_some_avg10, psi_full_avg10, cpu_utilization_pct, pressure_state, valid
) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);
)SQL";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(handle, insert_sql, -1, &stmt, nullptr) != SQLITE_OK) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        sqlite3_bind_text(stmt, 1, row.wall_timestamp.c_str(),
                          static_cast<int>(row.wall_timestamp.size()), sqlite_transient());
        sqlite3_bind_int64(stmt, 2, static_cast<sqlite3_int64>(row.monotonic_ns));
        sqlite3_bind_int64(stmt, 3, static_cast<sqlite3_int64>(row.sampling_interval_ms));
        sqlite3_bind_text(stmt, 4, row.source.c_str(), static_cast<int>(row.source.size()),
                          sqlite_transient());
        bind_optional_u64(stmt, 5, row.mem_total_bytes);
        bind_optional_u64(stmt, 6, row.mem_available_bytes);
        bind_optional_double(stmt, 7, row.mem_utilization_pct);
        bind_optional_double(stmt, 8, row.psi_some_avg10);
        bind_optional_double(stmt, 9, row.psi_full_avg10);
        bind_optional_double(stmt, 10, row.cpu_utilization_pct);
        sqlite3_bind_text(stmt, 11, row.pressure_state.c_str(),
                          static_cast<int>(row.pressure_state.size()), sqlite_transient());
        sqlite3_bind_int(stmt, 12, row.valid ? 1 : 0);

        const int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc != SQLITE_DONE) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }

        if (max_retained_rows > 0) {
            const char* prune_sql =
                "DELETE FROM metric_history WHERE id NOT IN "
                "(SELECT id FROM metric_history ORDER BY id DESC LIMIT ?);";
            sqlite3_stmt* prune_stmt = nullptr;
            if (sqlite3_prepare_v2(handle, prune_sql, -1, &prune_stmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_int64(prune_stmt, 1,
                                   static_cast<sqlite3_int64>(max_retained_rows));
                sqlite3_step(prune_stmt);
                sqlite3_finalize(prune_stmt);
            }
        }
        return core::Result<void>::ok();
    });
}

core::Result<std::vector<MetricHistoryRow>> MetadataRepository::recent_metric_samples(
    std::size_t limit) {
    if (!db_.is_open()) {
        return core::Result<std::vector<MetricHistoryRow>>::err(core::StatusCode::unavailable,
                                                                "database is not open", "db");
    }

    const char* sql =
        "SELECT wall_timestamp, monotonic_ns, sampling_interval_ms, source, "
        "mem_total_bytes, mem_available_bytes, mem_utilization_pct, "
        "psi_some_avg10, psi_full_avg10, cpu_utilization_pct, pressure_state, valid "
        "FROM metric_history ORDER BY id DESC LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw_handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return core::Result<std::vector<MetricHistoryRow>>::err(
            core::StatusCode::io_error, sqlite3_errmsg(db_.raw_handle()), "db");
    }
    sqlite3_bind_int64(stmt, 1, static_cast<sqlite3_int64>(limit));

    std::vector<MetricHistoryRow> rows;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        MetricHistoryRow r;
        r.wall_timestamp = col_text(stmt, 0);
        r.monotonic_ns = static_cast<std::uint64_t>(sqlite3_column_int64(stmt, 1));
        r.sampling_interval_ms = static_cast<std::uint64_t>(sqlite3_column_int64(stmt, 2));
        r.source = col_text(stmt, 3);
        r.mem_total_bytes = col_optional_u64(stmt, 4);
        r.mem_available_bytes = col_optional_u64(stmt, 5);
        r.mem_utilization_pct = col_optional_double(stmt, 6);
        r.psi_some_avg10 = col_optional_double(stmt, 7);
        r.psi_full_avg10 = col_optional_double(stmt, 8);
        r.cpu_utilization_pct = col_optional_double(stmt, 9);
        r.pressure_state = col_text(stmt, 10);
        r.valid = sqlite3_column_int(stmt, 11) != 0;
        rows.push_back(std::move(r));
    }
    sqlite3_finalize(stmt);
    return core::Result<std::vector<MetricHistoryRow>>::ok(std::move(rows));
}

core::Result<void> MetadataRepository::append_diagnostic_event(const core::LogRecord& record,
                                                               std::size_t max_retained_rows) {
    return db_.in_transaction([&](sqlite3* handle) -> core::Result<void> {
        const char* insert_sql = R"SQL(
INSERT INTO diagnostic_events (
    wall_timestamp, severity, component, event_id, message, sanitized_context
) VALUES (?, ?, ?, ?, ?, ?);
)SQL";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(handle, insert_sql, -1, &stmt, nullptr) != SQLITE_OK) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        const std::string sev(core::to_string(record.severity));
        const std::string safe_msg = core::sanitize_log_text(record.message);
        const std::string safe_ctx = core::sanitize_log_text(record.sanitized_context);

        sqlite3_bind_text(stmt, 1, record.timestamp_iso8601.c_str(),
                          static_cast<int>(record.timestamp_iso8601.size()), sqlite_transient());
        sqlite3_bind_text(stmt, 2, sev.c_str(), static_cast<int>(sev.size()), sqlite_transient());
        sqlite3_bind_text(stmt, 3, record.component.c_str(),
                          static_cast<int>(record.component.size()), sqlite_transient());
        sqlite3_bind_text(stmt, 4, record.event_id.c_str(),
                          static_cast<int>(record.event_id.size()), sqlite_transient());
        sqlite3_bind_text(stmt, 5, safe_msg.c_str(), static_cast<int>(safe_msg.size()),
                          sqlite_transient());
        sqlite3_bind_text(stmt, 6, safe_ctx.c_str(), static_cast<int>(safe_ctx.size()),
                          sqlite_transient());

        const int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc != SQLITE_DONE) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }

        if (max_retained_rows > 0) {
            const char* prune_sql =
                "DELETE FROM diagnostic_events WHERE id NOT IN "
                "(SELECT id FROM diagnostic_events ORDER BY id DESC LIMIT ?);";
            sqlite3_stmt* prune_stmt = nullptr;
            if (sqlite3_prepare_v2(handle, prune_sql, -1, &prune_stmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_int64(prune_stmt, 1,
                                   static_cast<sqlite3_int64>(max_retained_rows));
                sqlite3_step(prune_stmt);
                sqlite3_finalize(prune_stmt);
            }
        }
        return core::Result<void>::ok();
    });
}

core::Result<std::vector<core::LogRecord>> MetadataRepository::recent_diagnostic_events(
    std::size_t limit) {
    if (!db_.is_open()) {
        return core::Result<std::vector<core::LogRecord>>::err(core::StatusCode::unavailable,
                                                               "database is not open", "db");
    }

    const char* sql =
        "SELECT wall_timestamp, severity, component, event_id, message, sanitized_context "
        "FROM diagnostic_events ORDER BY id DESC LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw_handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return core::Result<std::vector<core::LogRecord>>::err(
            core::StatusCode::io_error, sqlite3_errmsg(db_.raw_handle()), "db");
    }
    sqlite3_bind_int64(stmt, 1, static_cast<sqlite3_int64>(limit));

    std::vector<core::LogRecord> rows;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        core::LogRecord r;
        r.timestamp_iso8601 = col_text(stmt, 0);
        const std::string sev = col_text(stmt, 1);
        if (sev == "DEBUG") {
            r.severity = core::LogSeverity::debug;
        } else if (sev == "WARN") {
            r.severity = core::LogSeverity::warn;
        } else if (sev == "ERROR") {
            r.severity = core::LogSeverity::error;
        } else if (sev == "CRITICAL") {
            r.severity = core::LogSeverity::critical;
        } else {
            r.severity = core::LogSeverity::info;
        }
        r.component = col_text(stmt, 2);
        r.event_id = col_text(stmt, 3);
        r.message = col_text(stmt, 4);
        r.sanitized_context = col_text(stmt, 5);
        rows.push_back(std::move(r));
    }
    sqlite3_finalize(stmt);
    return core::Result<std::vector<core::LogRecord>>::ok(std::move(rows));
}

core::Result<void> MetadataRepository::save_benchmark_record(const BenchmarkRecord& rec) {
    if (rec.run_id.empty() || rec.workload_id.empty()) {
        return core::Result<void>::err(core::StatusCode::invalid_argument,
                                       "run_id and workload_id must not be empty", "db");
    }
    return db_.in_transaction([&](sqlite3* handle) -> core::Result<void> {
        const char* sql = R"SQL(
INSERT INTO benchmark_records (
    run_id, workload_id, environment_json, config_json,
    median_latency_us, throughput_mb_s, status, created_at
) VALUES (?, ?, ?, ?, ?, ?, ?, ?)
ON CONFLICT(run_id) DO UPDATE SET
    status = excluded.status,
    median_latency_us = excluded.median_latency_us,
    throughput_mb_s = excluded.throughput_mb_s;
)SQL";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(handle, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        const std::string created =
            rec.created_at.empty() ? clock_.wall_now_iso8601() : rec.created_at;
        sqlite3_bind_text(stmt, 1, rec.run_id.c_str(), static_cast<int>(rec.run_id.size()),
                          sqlite_transient());
        sqlite3_bind_text(stmt, 2, rec.workload_id.c_str(),
                          static_cast<int>(rec.workload_id.size()), sqlite_transient());
        sqlite3_bind_text(stmt, 3, rec.environment_json.c_str(),
                          static_cast<int>(rec.environment_json.size()), sqlite_transient());
        sqlite3_bind_text(stmt, 4, rec.config_json.c_str(),
                          static_cast<int>(rec.config_json.size()), sqlite_transient());
        bind_optional_double(stmt, 5, rec.median_latency_us);
        bind_optional_double(stmt, 6, rec.throughput_mb_s);
        sqlite3_bind_text(stmt, 7, rec.status.c_str(), static_cast<int>(rec.status.size()),
                          sqlite_transient());
        sqlite3_bind_text(stmt, 8, created.c_str(), static_cast<int>(created.size()),
                          sqlite_transient());
        const int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc != SQLITE_DONE) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        return core::Result<void>::ok();
    });
}

core::Result<std::vector<BenchmarkRecord>> MetadataRepository::list_benchmark_records(
    std::size_t limit) {
    if (!db_.is_open()) {
        return core::Result<std::vector<BenchmarkRecord>>::err(core::StatusCode::unavailable,
                                                               "database is not open", "db");
    }
    const char* sql =
        "SELECT run_id, workload_id, environment_json, config_json, median_latency_us, "
        "throughput_mb_s, status, created_at FROM benchmark_records ORDER BY created_at DESC LIMIT ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw_handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return core::Result<std::vector<BenchmarkRecord>>::err(
            core::StatusCode::io_error, sqlite3_errmsg(db_.raw_handle()), "db");
    }
    sqlite3_bind_int64(stmt, 1, static_cast<sqlite3_int64>(limit));
    std::vector<BenchmarkRecord> out;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        BenchmarkRecord b;
        b.run_id = col_text(stmt, 0);
        b.workload_id = col_text(stmt, 1);
        b.environment_json = col_text(stmt, 2);
        b.config_json = col_text(stmt, 3);
        b.median_latency_us = col_optional_double(stmt, 4);
        b.throughput_mb_s = col_optional_double(stmt, 5);
        b.status = col_text(stmt, 6);
        b.created_at = col_text(stmt, 7);
        out.push_back(std::move(b));
    }
    sqlite3_finalize(stmt);
    return core::Result<std::vector<BenchmarkRecord>>::ok(std::move(out));
}

core::Result<void> MetadataRepository::save_config_backup(const ConfigBackupRecord& backup) {
    if (backup.backup_id.empty() || backup.config_json.empty()) {
        return core::Result<void>::err(core::StatusCode::invalid_argument,
                                       "backup_id and config_json must not be empty", "db");
    }
    return db_.in_transaction([&](sqlite3* handle) -> core::Result<void> {
        const char* sql =
            "INSERT INTO config_backups (backup_id, schema_version, config_json, reason, created_at) "
            "VALUES (?, ?, ?, ?, ?);";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(handle, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        const std::string created =
            backup.created_at.empty() ? clock_.wall_now_iso8601() : backup.created_at;
        sqlite3_bind_text(stmt, 1, backup.backup_id.c_str(),
                          static_cast<int>(backup.backup_id.size()), sqlite_transient());
        sqlite3_bind_int(stmt, 2, static_cast<int>(backup.schema_version));
        sqlite3_bind_text(stmt, 3, backup.config_json.c_str(),
                          static_cast<int>(backup.config_json.size()), sqlite_transient());
        sqlite3_bind_text(stmt, 4, backup.reason.c_str(), static_cast<int>(backup.reason.size()),
                          sqlite_transient());
        sqlite3_bind_text(stmt, 5, created.c_str(), static_cast<int>(created.size()),
                          sqlite_transient());
        const int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc != SQLITE_DONE) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        return core::Result<void>::ok();
    });
}

core::Result<std::vector<ConfigBackupRecord>> MetadataRepository::list_config_backups(
    std::size_t limit) {
    if (!db_.is_open()) {
        return core::Result<std::vector<ConfigBackupRecord>>::err(core::StatusCode::unavailable,
                                                                  "database is not open", "db");
    }
    const char* sql =
        "SELECT backup_id, schema_version, config_json, reason, created_at "
        "FROM config_backups ORDER BY rowid DESC LIMIT ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw_handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return core::Result<std::vector<ConfigBackupRecord>>::err(
            core::StatusCode::io_error, sqlite3_errmsg(db_.raw_handle()), "db");
    }
    sqlite3_bind_int64(stmt, 1, static_cast<sqlite3_int64>(limit));
    std::vector<ConfigBackupRecord> out;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        ConfigBackupRecord r;
        r.backup_id = col_text(stmt, 0);
        r.schema_version = static_cast<std::uint32_t>(sqlite3_column_int(stmt, 1));
        r.config_json = col_text(stmt, 2);
        r.reason = col_text(stmt, 3);
        r.created_at = col_text(stmt, 4);
        out.push_back(std::move(r));
    }
    sqlite3_finalize(stmt);
    return core::Result<std::vector<ConfigBackupRecord>>::ok(std::move(out));
}

core::Result<std::optional<ConfigBackupRecord>> MetadataRepository::load_config_backup(
    const std::string& backup_id) {
    if (!db_.is_open()) {
        return core::Result<std::optional<ConfigBackupRecord>>::err(
            core::StatusCode::unavailable, "database is not open", "db");
    }
    const char* sql =
        "SELECT backup_id, schema_version, config_json, reason, created_at "
        "FROM config_backups WHERE backup_id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw_handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return core::Result<std::optional<ConfigBackupRecord>>::err(
            core::StatusCode::io_error, sqlite3_errmsg(db_.raw_handle()), "db");
    }
    sqlite3_bind_text(stmt, 1, backup_id.c_str(), static_cast<int>(backup_id.size()),
                      sqlite_transient());
    const int rc = sqlite3_step(stmt);
    if (rc == SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return core::Result<std::optional<ConfigBackupRecord>>::ok(std::nullopt);
    }
    if (rc != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        return core::Result<std::optional<ConfigBackupRecord>>::err(
            core::StatusCode::io_error, sqlite3_errmsg(db_.raw_handle()), "db");
    }
    ConfigBackupRecord r;
    r.backup_id = col_text(stmt, 0);
    r.schema_version = static_cast<std::uint32_t>(sqlite3_column_int(stmt, 1));
    r.config_json = col_text(stmt, 2);
    r.reason = col_text(stmt, 3);
    r.created_at = col_text(stmt, 4);
    sqlite3_finalize(stmt);
    return core::Result<std::optional<ConfigBackupRecord>>::ok(std::move(r));
}

}  // namespace kernex::db
