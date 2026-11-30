#include "kernex/db/migrations.hpp"

#include <sqlite3.h>

#include <string>

namespace kernex::db {

namespace {

inline sqlite3_destructor_type sqlite_transient() noexcept {
    return reinterpret_cast<sqlite3_destructor_type>(-1);
}

constexpr std::string_view kSchemaV1Sql = R"SQL(
CREATE TABLE IF NOT EXISTS schema_migrations (
    version INTEGER PRIMARY KEY,
    name TEXT NOT NULL,
    applied_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS configuration (
    id INTEGER PRIMARY KEY CHECK (id = 1),
    schema_version INTEGER NOT NULL,
    sampling_interval_ms INTEGER NOT NULL,
    history_capacity INTEGER NOT NULL,
    stale_threshold_ms INTEGER NOT NULL,
    psi_elevated_some_avg10 REAL NOT NULL,
    psi_high_some_avg10 REAL NOT NULL,
    psi_critical_full_avg10 REAL NOT NULL,
    util_elevated_pct REAL NOT NULL,
    util_high_pct REAL NOT NULL,
    util_critical_pct REAL NOT NULL,
    sustained_window_samples INTEGER NOT NULL,
    policy_profile TEXT NOT NULL,
    updated_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS peers (
    peer_id TEXT PRIMARY KEY,
    endpoint TEXT NOT NULL,
    protocol_version TEXT NOT NULL,
    trust_status TEXT NOT NULL,
    quota_bytes INTEGER NOT NULL DEFAULT 0,
    last_health_check_at TEXT,
    enabled INTEGER NOT NULL DEFAULT 0,
    created_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS metric_history (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    wall_timestamp TEXT NOT NULL,
    monotonic_ns INTEGER NOT NULL,
    sampling_interval_ms INTEGER NOT NULL,
    source TEXT NOT NULL,
    mem_total_bytes INTEGER,
    mem_available_bytes INTEGER,
    mem_utilization_pct REAL,
    psi_some_avg10 REAL,
    psi_full_avg10 REAL,
    cpu_utilization_pct REAL,
    pressure_state TEXT NOT NULL,
    valid INTEGER NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_metric_history_mono ON metric_history(monotonic_ns DESC);

CREATE TABLE IF NOT EXISTS diagnostic_events (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    wall_timestamp TEXT NOT NULL,
    severity TEXT NOT NULL,
    component TEXT NOT NULL,
    event_id TEXT NOT NULL,
    message TEXT NOT NULL,
    sanitized_context TEXT
);

CREATE INDEX IF NOT EXISTS idx_diagnostic_events_ts ON diagnostic_events(wall_timestamp DESC);
)SQL";

}  // namespace

core::Result<std::uint32_t> current_schema_version(Database& db) {
    if (!db.is_open()) {
        return core::Result<std::uint32_t>::err(core::StatusCode::unavailable,
                                                 "database is not open", "db");
    }

    auto ensure_res = db.exec(
        "CREATE TABLE IF NOT EXISTS schema_migrations ("
        "version INTEGER PRIMARY KEY, name TEXT NOT NULL, applied_at TEXT NOT NULL);");
    if (!ensure_res) {
        return core::Result<std::uint32_t>::err(ensure_res.error().code,
                                                 ensure_res.error().message, "db");
    }

    sqlite3_stmt* stmt = nullptr;
    const int rc = sqlite3_prepare_v2(
        db.raw_handle(), "SELECT COALESCE(MAX(version), 0) FROM schema_migrations;", -1, &stmt,
        nullptr);
    if (rc != SQLITE_OK) {
        return core::Result<std::uint32_t>::err(core::StatusCode::io_error,
                                                 sqlite3_errmsg(db.raw_handle()), "db");
    }

    std::uint32_t version = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        version = static_cast<std::uint32_t>(sqlite3_column_int(stmt, 0));
    }
    sqlite3_finalize(stmt);
    return core::Result<std::uint32_t>::ok(version);
}

core::Result<void> apply_migrations(Database& db, const core::IClock& clock) {
    auto ver_res = current_schema_version(db);
    if (!ver_res) {
        return core::Result<void>::err(ver_res.error().code, ver_res.error().message, "db");
    }

    if (ver_res.value() >= 1U) {
        return core::Result<void>::ok();
    }

    return db.in_transaction([&](sqlite3* handle) -> core::Result<void> {
        char* err_msg = nullptr;
        const std::string sql(kSchemaV1Sql);
        if (sqlite3_exec(handle, sql.c_str(), nullptr, nullptr, &err_msg) != SQLITE_OK) {
            std::string msg = err_msg ? err_msg : "migration v1 failed";
            if (err_msg) {
                sqlite3_free(err_msg);
            }
            return core::Result<void>::err(core::StatusCode::io_error, std::move(msg), "db");
        }

        sqlite3_stmt* stmt = nullptr;
        const char* insert_sql =
            "INSERT INTO schema_migrations (version, name, applied_at) VALUES (1, "
            "'0001_initial_schema', ?);";
        if (sqlite3_prepare_v2(handle, insert_sql, -1, &stmt, nullptr) != SQLITE_OK) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        const std::string now = clock.wall_now_iso8601();
        sqlite3_bind_text(stmt, 1, now.c_str(), static_cast<int>(now.size()),
                          sqlite_transient());
        const int step_rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (step_rc != SQLITE_DONE) {
            return core::Result<void>::err(core::StatusCode::io_error, sqlite3_errmsg(handle),
                                           "db");
        }
        return core::Result<void>::ok();
    });
}

}  // namespace kernex::db
