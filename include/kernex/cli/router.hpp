#pragma once

#include "kernex/cli/command.hpp"
#include "kernex/cli/exit_codes.hpp"

#include <string>
#include <vector>

namespace kernex::cli {

[[nodiscard]] ExitCode dispatch_command(const std::vector<std::string>& argv, CliContext& ctx);

}  // namespace kernex::cli
