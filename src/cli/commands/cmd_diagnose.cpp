#include "kernex/cli/command.hpp"

#include "kernex/core/version.hpp"
#include "kernex/db/database.hpp"
#include "kernex/db/migrations.hpp"
#include "kernex/db/repositories.hpp"
#include "kernex/monitor/diagnosis.hpp"
#include "kernex/monitor/diagnostics_bundle.hpp"
#include "kernex/monitor/sampler.hpp"

#include <ostream>
#include <string>

namespace kernex::cli {

ExitCode handle_diagnose(const CliContext& ctx) {
    if (ctx.adapter == nullptr || ctx.clock == nullptr || ctx.out == nullptr) {
        return ExitCode::internal_error;
    }

    std::string export_path;
    std::string db_path;
    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        if (ctx.args[i] == "--export" && i + 1 < ctx.args.size()) {
            export_path = ctx.args[++i];
        } else if (ctx.args[i] == "--db" && i + 1 < ctx.args.size()) {
            db_path = ctx.args[++i];
        } else {
            if (ctx.err) {
                *ctx.err << "Unknown diagnose option: " << ctx.args[i] << '\n';
            }
            return ExitCode::invalid_arguments;
        }
    }

    bool db_ok = false;
    if (!db_path.empty()) {
        db::Database db;
        if (db.open(db_path) && db::apply_migrations(db, *ctx.clock)) {
            db_ok = true;
            db::MetadataRepository repo(db, *ctx.clock);
            core::LogRecord rec{ctx.clock->wall_now_iso8601(),
                                core::LogSeverity::info,
                                "diagnose",
                                "KX-DIAG-001",
                                "Executed diagnostic check",
                                ""};
            (void)repo.append_diagnostic_event(rec);
        }
    }

    monitor::MonitorSampler sampler(*ctx.adapter, *ctx.clock, ctx.config, ctx.logger);
    const auto snap = sampler.sample_once(5);
    const auto caps = ctx.adapter->query_capabilities();
    const auto health = monitor::evaluate_component_health(caps, snap, db_ok);

    monitor::DiagnosticBundle bundle;
    bundle.generated_at_iso8601 = ctx.clock->wall_now_iso8601();
    bundle.kernex_version = std::string(core::get_build_metadata().version);
    bundle.capabilities = caps;
    bundle.config = ctx.config;
    bundle.health_checks = health;
    bundle.latest_snapshot = snap;
    if (ctx.log_sink) {
        bundle.sanitized_logs = ctx.log_sink->snapshot();
    }

    if (!export_path.empty()) {
        const auto res = bundle.write_to_file(export_path);
        if (!res) {
            if (ctx.err) {
                *ctx.err << res.error().format() << '\n';
            }
            return ExitCode::internal_error;
        }
    }

    if (ctx.json_output) {
        *ctx.out << bundle.to_json() << '\n';
    } else {
        *ctx.out << "KERNEX Diagnostics\n"
                 << "  Generated: " << bundle.generated_at_iso8601 << '\n'
                 << "  Version:   " << bundle.kernex_version << '\n'
                 << "\nComponent Health:\n";
        for (const auto& h : health) {
            *ctx.out << "  - " << h.component << ": " << monitor::to_string(h.status) << " ("
                     << h.detail << ")\n";
        }
        if (!export_path.empty()) {
            *ctx.out << "\nExported sanitized diagnostic bundle to: " << export_path << '\n';
        }
    }

    return ExitCode::ok;
}

}  // namespace kernex::cli
