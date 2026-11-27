#pragma once

#include "kernex/core/clock.hpp"
#include "kernex/core/result.hpp"
#include "kernex/db/database.hpp"

#include <cstdint>

namespace kernex::db {

[[nodiscard]] core::Result<std::uint32_t> current_schema_version(Database& db);
[[nodiscard]] core::Result<void> apply_migrations(Database& db, const core::IClock& clock);

}  // namespace kernex::db
