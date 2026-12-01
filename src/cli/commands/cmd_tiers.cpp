#include "kernex/cli/command.hpp"

#include "kernex/cli/formatter.hpp"
#include "kernex/core/tier.hpp"

#include <ostream>

namespace kernex::cli {

ExitCode handle_tiers(const CliContext& ctx) {
    if (ctx.adapter == nullptr || ctx.out == nullptr) {
        return ExitCode::internal_error;
    }
    if (!ctx.args.empty()) {
        if (ctx.err) {
            *ctx.err << "Unknown tiers option: " << ctx.args[0] << '\n';
        }
        return ExitCode::invalid_arguments;
    }

    const auto tiers = ctx.adapter->discover_tiers();
    if (ctx.json_output) {
        *ctx.out << "{\"tiers\":[";
        for (std::size_t i = 0; i < tiers.size(); ++i) {
            if (i > 0) {
                *ctx.out << ',';
            }
            *ctx.out << "{\"kind\":\"" << core::to_string(tiers[i].kind) << "\",\"name\":\""
                     << tiers[i].name << "\",\"state\":\"" << core::to_string(tiers[i].state)
                     << "\",\"capacity_bytes\":" << tiers[i].capacity_bytes
                     << ",\"used_bytes\":" << tiers[i].used_bytes
                     << ",\"available_bytes\":" << tiers[i].available_bytes
                     << ",\"is_local\":" << (tiers[i].is_local ? "true" : "false")
                     << ",\"notes\":\"" << tiers[i].notes << "\"}";
        }
        *ctx.out << "]}\n";
    } else {
        *ctx.out << "KERNEX Memory Tier Inventory (Read-Only)\n";
        for (const auto& t : tiers) {
            *ctx.out << "  - " << t.name << " [" << core::to_string(t.kind) << "]\n"
                     << "      state:     " << core::to_string(t.state) << '\n'
                     << "      locality:  " << (t.is_local ? "local" : "remote") << '\n';
            if (t.state == core::CapabilityState::supported) {
                *ctx.out << "      capacity:  " << format_bytes_human(t.capacity_bytes) << '\n'
                         << "      used:      " << format_bytes_human(t.used_bytes) << '\n'
                         << "      available: " << format_bytes_human(t.available_bytes) << '\n';
            }
            if (!t.notes.empty()) {
                *ctx.out << "      notes:     " << t.notes << '\n';
            }
        }
    }
    return ExitCode::ok;
}

}  // namespace kernex::cli
