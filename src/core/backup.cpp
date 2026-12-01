#include "kernex/core/backup.hpp"

#include <fstream>
#include <sstream>

namespace kernex::core {

bool key_requires_confirmation(std::string_view key) noexcept {
    return key == "enable_remote_memory" || key == "enable_local_compression" ||
           key == "max_local_memory_budget_mb" || key == "max_remote_memory_budget_mb";
}

std::string format_planned_changes(const std::vector<PlannedChange>& changes) {
    std::ostringstream oss;
    oss << "Planned configuration changes:\n";
    for (const auto& c : changes) {
        oss << "  - " << c.key << ": " << c.old_value << " -> " << c.new_value;
        if (c.requires_confirmation) {
            oss << " [requires --yes confirmation]";
        }
        oss << '\n';
        if (!c.rollback_hint.empty()) {
            oss << "    rollback: " << c.rollback_hint << '\n';
        }
    }
    return oss.str();
}

Result<void> write_config_backup_file(const std::string& path, const MonitoringConfig& cfg) {
    if (path.empty()) {
        return Result<void>::err(StatusCode::invalid_argument,
                                 "backup file path must not be empty", "backup");
    }
    std::ofstream ofs(path, std::ios::out | std::ios::trunc);
    if (!ofs.is_open()) {
        return Result<void>::err(StatusCode::io_error, "unable to open backup file for writing",
                                 "backup");
    }
    ofs << cfg.to_json() << '\n';
    if (!ofs.good()) {
        return Result<void>::err(StatusCode::io_error, "failed writing config backup file",
                                 "backup");
    }
    return Result<void>::ok();
}

}  // namespace kernex::core
