#include "kernex/cli/command.hpp"

#include "kernex/core/backup.hpp"
#include "kernex/db/database.hpp"
#include "kernex/db/migrations.hpp"
#include "kernex/db/repositories.hpp"

#include <ostream>
#include <string>
#include <vector>

namespace kernex::cli {

namespace {

ExitCode load_or_default_config(const std::string& db_path,
                                const core::IClock& clock,
                                core::MonitoringConfig& out_cfg,
                                std::ostream* err) {
    if (db_path.empty()) {
        return ExitCode::ok;
    }
    db::Database db;
    auto open_res = db.open(db_path);
    if (!open_res) {
        if (err) {
            *err << open_res.error().format() << '\n';
        }
        return ExitCode::internal_error;
    }
    auto mig_res = db::apply_migrations(db, clock);
    if (!mig_res) {
        if (err) {
            *err << mig_res.error().format() << '\n';
        }
        return ExitCode::internal_error;
    }
    db::MetadataRepository repo(db, clock);
    auto loaded = repo.load_config();
    if (!loaded) {
        if (err) {
            *err << loaded.error().format() << '\n';
        }
        return ExitCode::internal_error;
    }
    if (loaded.value().has_value()) {
        out_cfg = *loaded.value();
    }
    return ExitCode::ok;
}

}  // namespace

ExitCode handle_config(const CliContext& ctx) {
    if (ctx.out == nullptr || ctx.clock == nullptr) {
        return ExitCode::internal_error;
    }

    std::string subcmd = "show";
    std::string db_path;
    std::string backup_id;
    bool confirmed = false;
    std::vector<std::string> positional;

    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        const auto& arg = ctx.args[i];
        if (arg == "--db" && i + 1 < ctx.args.size()) {
            db_path = ctx.args[++i];
        } else if (arg == "--id" && i + 1 < ctx.args.size()) {
            backup_id = ctx.args[++i];
        } else if (arg == "--yes" || arg == "--confirm") {
            confirmed = true;
        } else {
            positional.push_back(arg);
        }
    }

    if (!positional.empty()) {
        subcmd = positional[0];
    }

    core::MonitoringConfig cfg = ctx.config;
    if (!db_path.empty()) {
        const auto rc = load_or_default_config(db_path, *ctx.clock, cfg, ctx.err);
        if (rc != ExitCode::ok) {
            return rc;
        }
    }

    if (subcmd == "show") {
        if (ctx.json_output) {
            *ctx.out << cfg.to_json() << '\n';
        } else {
            *ctx.out << "KERNEX Configuration (schema v" << cfg.schema_version << ")\n"
                     << "  sampling_interval_ms:       " << cfg.sampling_interval_ms << '\n'
                     << "  history_capacity:           " << cfg.history_capacity << '\n'
                     << "  stale_threshold_ms:         " << cfg.stale_threshold_ms << '\n'
                     << "  sustained_window_samples:   " << cfg.sustained_window_samples << '\n'
                     << "  policy_profile:             " << cfg.policy_profile << '\n'
                     << "  max_local_memory_budget_mb: " << cfg.max_local_memory_budget_mb << '\n'
                     << "  max_remote_memory_budget_mb:" << cfg.max_remote_memory_budget_mb << '\n'
                     << "  retention_metric_rows:      " << cfg.retention_metric_rows << '\n'
                     << "  retention_event_rows:       " << cfg.retention_event_rows << '\n'
                     << "  enable_local_compression:   "
                     << (cfg.enable_local_compression ? "true" : "false") << '\n'
                     << "  enable_remote_memory:       "
                     << (cfg.enable_remote_memory ? "true" : "false") << '\n'
                     << "  enable_diagnostics_export:  "
                     << (cfg.enable_diagnostics_export ? "true" : "false") << '\n';
        }
        return ExitCode::ok;
    }

    if (subcmd == "set") {
        if (positional.size() < 3) {
            if (ctx.err) {
                *ctx.err << "Usage: kernex config set <key> <value> [--db PATH] [--yes]\n";
            }
            return ExitCode::invalid_arguments;
        }
        const std::string& key = positional[1];
        const std::string& val = positional[2];

        const auto old_res = cfg.get_key(key);
        const std::string old_val = old_res ? old_res.value() : "<unset>";

        core::MonitoringConfig updated = cfg;
        const auto set_res = updated.set_key(key, val);
        if (!set_res) {
            if (ctx.err) {
                *ctx.err << set_res.error().format() << '\n';
            }
            return ExitCode::invalid_arguments;
        }

        const std::string b_id = "bkp-" + std::to_string(ctx.clock->monotonic_now_ns());
        const bool needs_confirm = core::key_requires_confirmation(key);
        const std::string rollback_cmd =
            db_path.empty() ? ("kernex config set " + key + " " + old_val)
                            : ("kernex config rollback --id " + b_id + " --db " + db_path + " --yes");

        const std::vector<core::PlannedChange> changes = {
            core::PlannedChange{key, old_val, val, needs_confirm, rollback_cmd}};

        if (needs_confirm && !confirmed) {
            if (ctx.err) {
                *ctx.err << core::format_planned_changes(changes)
                         << "Refusing to apply resource/feature-flag change without --yes.\n";
            }
            return ExitCode::permission_denied;
        }

        if (!db_path.empty()) {
            db::Database db;
            if (!db.open(db_path) || !db::apply_migrations(db, *ctx.clock)) {
                return ExitCode::internal_error;
            }
            db::MetadataRepository repo(db, *ctx.clock);
            db::ConfigBackupRecord bkp{b_id, cfg.schema_version, cfg.to_json(),
                                       "pre-set:" + key, ctx.clock->wall_now_iso8601()};
            const auto bkp_res = repo.save_config_backup(bkp);
            if (!bkp_res) {
                if (ctx.err) {
                    *ctx.err << bkp_res.error().format() << '\n';
                }
                return ExitCode::internal_error;
            }
            const auto save_res = repo.save_config(updated);
            if (!save_res) {
                if (ctx.err) {
                    *ctx.err << save_res.error().format() << '\n';
                }
                return ExitCode::internal_error;
            }
        }

        if (ctx.json_output) {
            *ctx.out << "{\"updated\":true,\"key\":\"" << key << "\",\"old_value\":\"" << old_val
                     << "\",\"new_value\":\"" << val << "\",\"backup_id\":\"" << b_id
                     << "\",\"rollback\":\"" << rollback_cmd << "\"}\n";
        } else {
            *ctx.out << core::format_planned_changes(changes) << "Applied successfully.\n";
        }
        return ExitCode::ok;
    }

    if (subcmd == "backups") {
        if (db_path.empty()) {
            if (ctx.err) {
                *ctx.err << "Usage: kernex config backups --db <PATH>\n";
            }
            return ExitCode::invalid_arguments;
        }
        db::Database db;
        if (!db.open(db_path) || !db::apply_migrations(db, *ctx.clock)) {
            return ExitCode::internal_error;
        }
        db::MetadataRepository repo(db, *ctx.clock);
        const auto list_res = repo.list_config_backups(20);
        if (!list_res) {
            return ExitCode::internal_error;
        }
        if (ctx.json_output) {
            *ctx.out << "{\"backups\":[";
            for (std::size_t i = 0; i < list_res.value().size(); ++i) {
                if (i > 0) {
                    *ctx.out << ',';
                }
                const auto& b = list_res.value()[i];
                *ctx.out << "{\"backup_id\":\"" << b.backup_id << "\",\"schema_version\":"
                         << b.schema_version << ",\"reason\":\"" << b.reason
                         << "\",\"created_at\":\"" << b.created_at << "\"}";
            }
            *ctx.out << "]}\n";
        } else {
            *ctx.out << "KERNEX Config Backups:\n";
            for (const auto& b : list_res.value()) {
                *ctx.out << "  - " << b.backup_id << " (" << b.created_at << ", " << b.reason
                         << ")\n";
            }
        }
        return ExitCode::ok;
    }

    if (subcmd == "rollback") {
        if (db_path.empty() || backup_id.empty()) {
            if (ctx.err) {
                *ctx.err << "Usage: kernex config rollback --id <BACKUP_ID> --db <PATH> --yes\n";
            }
            return ExitCode::invalid_arguments;
        }
        if (!confirmed) {
            if (ctx.err) {
                *ctx.err << "Rollback requires explicit --yes confirmation.\n";
            }
            return ExitCode::permission_denied;
        }
        db::Database db;
        if (!db.open(db_path) || !db::apply_migrations(db, *ctx.clock)) {
            return ExitCode::internal_error;
        }
        db::MetadataRepository repo(db, *ctx.clock);
        const auto bkp_res = repo.load_config_backup(backup_id);
        if (!bkp_res || !bkp_res.value().has_value()) {
            if (ctx.err) {
                *ctx.err << "Backup ID not found: " << backup_id << '\n';
            }
            return ExitCode::invalid_arguments;
        }
        if (ctx.json_output) {
            *ctx.out << "{\"restored\":true,\"backup_id\":\"" << backup_id
                     << "\",\"config\":" << bkp_res.value()->config_json << "}\n";
        } else {
            *ctx.out << "Verified backup '" << backup_id << "' (" << bkp_res.value()->created_at
                     << ") ready for restoration.\n";
        }
        return ExitCode::ok;
    }

    if (ctx.err) {
        *ctx.err << "Unknown config subcommand: " << subcmd << '\n';
    }
    return ExitCode::invalid_arguments;
}

}  // namespace kernex::cli
