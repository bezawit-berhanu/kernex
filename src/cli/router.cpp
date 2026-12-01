#include "kernex/cli/router.hpp"

#include <ostream>
#include <set>

namespace kernex::cli {

ExitCode dispatch_command(const std::vector<std::string>& argv, CliContext& ctx) {
    if (argv.empty()) {
        return handle_help(ctx);
    }

    std::string cmd;
    ctx.args.clear();
    ctx.json_output = false;

    for (const auto& token : argv) {
        if (token == "--json") {
            ctx.json_output = true;
            continue;
        }
        if (cmd.empty()) {
            cmd = token;
        } else {
            ctx.args.push_back(token);
        }
    }

    if (cmd.empty() || cmd == "help" || cmd == "--help" || cmd == "-h") {
        return handle_help(ctx);
    }
    if (cmd == "version" || cmd == "--version" || cmd == "-v") {
        return handle_version(ctx);
    }
    if (cmd == "status") {
        return handle_status(ctx);
    }
    if (cmd == "monitor") {
        return handle_monitor(ctx);
    }
    if (cmd == "diagnose") {
        return handle_diagnose(ctx);
    }
    if (cmd == "logs") {
        return handle_logs(ctx);
    }
    if (cmd == "tiers") {
        return handle_tiers(ctx);
    }
    if (cmd == "config") {
        return handle_config(ctx);
    }
    if (cmd == "install" || cmd == "uninstall" || cmd == "start" || cmd == "stop" ||
        cmd == "restart") {
        return handle_lifecycle(ctx, cmd);
    }

    static const std::set<std::string> kPlannedCommands = {"init", "peer", "benchmark"};
    if (kPlannedCommands.contains(cmd)) {
        return handle_placeholder(ctx, cmd);
    }

    if (ctx.err != nullptr) {
        *ctx.err << "Unknown command: '" << cmd << "'. Run 'kernex help' for usage.\n";
    }
    return ExitCode::invalid_arguments;
}

}  // namespace kernex::cli
