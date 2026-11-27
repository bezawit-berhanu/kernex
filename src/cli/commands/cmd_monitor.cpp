#include "kernex/cli/command.hpp"

#include "kernex/cli/formatter.hpp"
#include "kernex/monitor/diagnosis.hpp"
#include "kernex/monitor/sampler.hpp"

#include <chrono>
#include <cstdlib>
#include <ostream>
#include <thread>

namespace kernex::cli {

ExitCode handle_monitor(const CliContext& ctx) {
    if (ctx.adapter == nullptr || ctx.clock == nullptr || ctx.out == nullptr) {
        return ExitCode::internal_error;
    }

    std::size_t samples = 3;
    std::uint64_t interval_ms = ctx.config.sampling_interval_ms;

    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        if (ctx.args[i] == "--samples" && i + 1 < ctx.args.size()) {
            const long v = std::strtol(ctx.args[++i].c_str(), nullptr, 10);
            if (v <= 0 || v > 1000) {
                if (ctx.err) {
                    *ctx.err << "Invalid --samples value (must be 1..1000)\n";
                }
                return ExitCode::invalid_arguments;
            }
            samples = static_cast<std::size_t>(v);
        } else if (ctx.args[i] == "--interval" && i + 1 < ctx.args.size()) {
            const long v = std::strtol(ctx.args[++i].c_str(), nullptr, 10);
            if (v < 50 || v > 60000) {
                if (ctx.err) {
                    *ctx.err << "Invalid --interval value (must be 50..60000 ms)\n";
                }
                return ExitCode::invalid_arguments;
            }
            interval_ms = static_cast<std::uint64_t>(v);
        } else {
            if (ctx.err) {
                *ctx.err << "Unknown monitor option: " << ctx.args[i] << '\n';
            }
            return ExitCode::invalid_arguments;
        }
    }

    auto cfg = ctx.config;
    cfg.sampling_interval_ms = interval_ms;
    monitor::MonitorSampler sampler(*ctx.adapter, *ctx.clock, cfg, ctx.logger);
    monitor::DiagnosisEngine engine(cfg);

    const auto caps = ctx.adapter->query_capabilities();
    const auto tiers = ctx.adapter->discover_tiers();

    for (std::size_t s = 0; s < samples; ++s) {
        const auto snap = sampler.sample_once(5);
        const auto diag = engine.diagnose(sampler.history().recent(cfg.sustained_window_samples),
                                          ctx.clock->monotonic_now_ns());

        if (ctx.json_output) {
            *ctx.out << format_status_json(snap, caps, tiers, diag, false) << '\n';
        } else {
            *ctx.out << "--- Sample " << (s + 1) << "/" << samples << " ---\n"
                     << format_status_text(snap, caps, tiers, diag, false);
        }

        if (s + 1 < samples) {
            std::this_thread::sleep_for(std::chrono::milliseconds(interval_ms));
        }
    }

    return ExitCode::ok;
}

}  // namespace kernex::cli
