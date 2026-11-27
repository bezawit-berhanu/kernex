#include "kernex/cli/command.hpp"

#include "kernex/cli/formatter.hpp"
#include "kernex/db/database.hpp"
#include "kernex/db/migrations.hpp"
#include "kernex/db/repositories.hpp"
#include "kernex/monitor/diagnosis.hpp"
#include "kernex/monitor/sampler.hpp"

#include <ostream>
#include <string>

namespace kernex::cli {

ExitCode handle_status(const CliContext& ctx) {
    if (ctx.adapter == nullptr || ctx.clock == nullptr || ctx.out == nullptr) {
        return ExitCode::internal_error;
    }

    std::string db_path;
    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        if (ctx.args[i] == "--db" && i + 1 < ctx.args.size()) {
            db_path = ctx.args[++i];
        } else {
            if (ctx.err) {
                *ctx.err << "Unknown status option: " << ctx.args[i] << '\n';
            }
            return ExitCode::invalid_arguments;
        }
    }

    monitor::MonitorSampler sampler(*ctx.adapter, *ctx.clock, ctx.config, ctx.logger);
    const auto snap = sampler.sample_once(5);
    const auto caps = ctx.adapter->query_capabilities();
    const auto tiers = ctx.adapter->discover_tiers();

    monitor::DiagnosisEngine engine(ctx.config);
    const auto diag =
        engine.diagnose(sampler.history().recent(ctx.config.sustained_window_samples),
                        ctx.clock->monotonic_now_ns());

    if (!db_path.empty()) {
        db::Database db;
        if (db.open(db_path) && db::apply_migrations(db, *ctx.clock)) {
            db::MetadataRepository repo(db, *ctx.clock);
            db::MetricHistoryRow row;
            row.wall_timestamp = snap.wall_timestamp_iso8601;
            row.monotonic_ns = snap.monotonic_ns;
            row.sampling_interval_ms = snap.sampling_interval_ms;
            row.source = snap.source;
            if (snap.memory.total_bytes.valid()) {
                row.mem_total_bytes = snap.memory.total_bytes.value;
            }
            if (snap.memory.available_bytes.valid()) {
                row.mem_available_bytes = snap.memory.available_bytes.value;
            }
            if (snap.memory.utilization_percent.valid()) {
                row.mem_utilization_pct = snap.memory.utilization_percent.value;
            }
            if (snap.psi.some_avg10.valid()) {
                row.psi_some_avg10 = snap.psi.some_avg10.value;
            }
            if (snap.psi.full_avg10.valid()) {
                row.psi_full_avg10 = snap.psi.full_avg10.value;
            }
            if (snap.cpu.utilization_percent.valid()) {
                row.cpu_utilization_pct = snap.cpu.utilization_percent.value;
            }
            row.pressure_state = std::string(monitor::to_string(diag.classification.state));
            row.valid = snap.valid;
            (void)repo.append_metric_sample(row, ctx.config.history_capacity);
        }
    }

    if (ctx.json_output) {
        *ctx.out << format_status_json(snap, caps, tiers, diag, false) << '\n';
    } else {
        *ctx.out << format_status_text(snap, caps, tiers, diag, false);
    }
    return ExitCode::ok;
}

}  // namespace kernex::cli
