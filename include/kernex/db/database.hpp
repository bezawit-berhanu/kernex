#pragma once

#include "kernex/core/result.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

struct sqlite3;

namespace kernex::db {

class Database {
public:
    Database() = default;
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&& other) noexcept;
    Database& operator=(Database&& other) noexcept;

    [[nodiscard]] core::Result<void> open(const std::string& path);
    void close() noexcept;
    [[nodiscard]] bool is_open() const noexcept { return handle_ != nullptr; }

    [[nodiscard]] core::Result<void> exec(std::string_view sql);
    [[nodiscard]] core::Result<void> in_transaction(
        const std::function<core::Result<void>(sqlite3*)>& fn);

    [[nodiscard]] sqlite3* raw_handle() noexcept { return handle_; }
    [[nodiscard]] const std::string& path() const noexcept { return path_; }

private:
    sqlite3* handle_{nullptr};
    std::string path_;
};

}  // namespace kernex::db
