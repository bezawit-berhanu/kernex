#include "kernex/db/database.hpp"

#include <sqlite3.h>

#if !defined(_WIN32)
#include <sys/stat.h>
#endif

#include <utility>

namespace kernex::db {

Database::~Database() {
    close();
}

Database::Database(Database&& other) noexcept
    : handle_(other.handle_), path_(std::move(other.path_)) {
    other.handle_ = nullptr;
}

Database& Database::operator=(Database&& other) noexcept {
    if (this != &other) {
        close();
        handle_ = other.handle_;
        path_ = std::move(other.path_);
        other.handle_ = nullptr;
    }
    return *this;
}

core::Result<void> Database::open(const std::string& path) {
    close();
    if (path.empty()) {
        return core::Result<void>::err(core::StatusCode::invalid_argument,
                                       "database path must not be empty", "db");
    }

    sqlite3* db = nullptr;
    const int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX;
    const int rc = sqlite3_open_v2(path.c_str(), &db, flags, nullptr);
    if (rc != SQLITE_OK) {
        std::string msg = db ? sqlite3_errmsg(db) : "failed to open sqlite database";
        if (db) {
            sqlite3_close(db);
        }
        return core::Result<void>::err(core::StatusCode::io_error, std::move(msg), "db");
    }

    handle_ = db;
    path_ = path;

#if !defined(_WIN32)
    if (path != ":memory:") {
        ::chmod(path.c_str(), S_IRUSR | S_IWUSR);
    }
#endif

    sqlite3_busy_timeout(handle_, 3000);
    auto pragma_res = exec("PRAGMA foreign_keys = ON; PRAGMA journal_mode = WAL;");
    if (!pragma_res) {
        return pragma_res;
    }

    return core::Result<void>::ok();
}

void Database::close() noexcept {
    if (handle_ != nullptr) {
        sqlite3_close_v2(handle_);
        handle_ = nullptr;
    }
    path_.clear();
}

core::Result<void> Database::exec(std::string_view sql) {
    if (!is_open()) {
        return core::Result<void>::err(core::StatusCode::unavailable, "database is not open", "db");
    }
    char* err_msg = nullptr;
    const std::string sql_str(sql);
    const int rc = sqlite3_exec(handle_, sql_str.c_str(), nullptr, nullptr, &err_msg);
    if (rc != SQLITE_OK) {
        std::string msg = err_msg ? err_msg : "sqlite exec failed";
        if (err_msg) {
            sqlite3_free(err_msg);
        }
        return core::Result<void>::err(core::StatusCode::io_error, std::move(msg), "db");
    }
    return core::Result<void>::ok();
}

core::Result<void> Database::in_transaction(
    const std::function<core::Result<void>(sqlite3*)>& fn) {
    if (!is_open()) {
        return core::Result<void>::err(core::StatusCode::unavailable, "database is not open", "db");
    }
    auto begin_res = exec("BEGIN IMMEDIATE;");
    if (!begin_res) {
        return begin_res;
    }
    auto res = fn(handle_);
    if (!res) {
        (void)exec("ROLLBACK;");
        return res;
    }
    auto commit_res = exec("COMMIT;");
    if (!commit_res) {
        (void)exec("ROLLBACK;");
        return commit_res;
    }
    return core::Result<void>::ok();
}

}  // namespace kernex::db
