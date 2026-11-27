#include "kernex/cli/command.hpp"

#include <ostream>

namespace kernex::cli {

ExitCode handle_placeholder(const CliContext& ctx, const std::string& command_name) {
    if (ctx.out != nullptr) {
        if (ctx.json_output) {
            *ctx.out << "{\"command\":\"" << command_name
                     << "\",\"status\":\"unsupported\",\"reason\":\"Planned for Sprints 3-6\"}\n";
        } else {
            *ctx.out << "Command 'kernex " << command_name
                     << "' is a Sprint 1 placeholder and is not yet implemented (planned for "
                        "Sprints 3-6).\n";
        }
    }
    return ExitCode::unsupported_platform;
}

}  // namespace kernex::cli
