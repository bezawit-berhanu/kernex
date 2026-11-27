#include "kernex/cli/command.hpp"

#include "kernex/cli/formatter.hpp"
#include "kernex/monitor/diagnosis.hpp"
#include "kernex/monitor/sampler.hpp"

#include <ostream>

namespace kernex::cli {

ExitCode handle_status(const CliContext& ctx) {
    if (ctx.adapter == nullptr || ctx.clock == nullptr || ctx.out == nullptr) {
        return ExitCode::internal_error;
    }

    monitor::MonitorSampler sampler(*ctx.adapter, *ctx.clock, ctx.config, ctx.logger);
    const auto snap = sampler.sample_once(5);
    const auto caps = ctx.adapter->query_capabilities();
    const auto tiers = ctx.adapter->discover_tiers();

    monitor::DiagnosisEngine engine(ctx.config);
    const auto diag =
        engine.diagnose(sampler.history().recent(ctx.config.sustained_window_samples),
                        ctx.clock->monotonic_now_ns());

    if (ctx.json_output) {
        *ctx.out << format_status_json(snap, caps, tiers, diag, false) << '\n';
    } else {
        *ctx.out << format_status_text(snap, caps, tiers, diag, false);
    }
    return ExitCode::ok;
}

}  // namespace kernex::cli
