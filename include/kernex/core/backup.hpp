#pragma once

#include "kernex/core/config.hpp"
#include "kernex/core/result.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace kernex::core {

struct PlannedChange {
    std::string key;
    std::string old_value;
    std::string new_value;
    bool requires_confirmation{false};
    std::string rollback_hint;
};

[[nodiscard]] bool key_requires_confirmation(std::string_view key) noexcept;

[[nodiscard]] std::string format_planned_changes(const std::vector<PlannedChange>& changes);

[[nodiscard]] Result<void> write_config_backup_file(const std::string& path,
                                                    const MonitoringConfig& cfg);

}  // namespace kernex::core
