#pragma once

#include "kernex/cli/exit_codes.hpp"
#include "kernex/core/clock.hpp"
#include "kernex/core/config.hpp"
#include "kernex/core/logging.hpp"
#include "kernex/platform/adapter.hpp"

#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

namespace kernex::cli {

struct CliContext {
    std::vector<std::string> args;
    bool json_output{false};
    std::ostream* out{nullptr};
    std::ostream* err{nullptr};
    const core::IClock* clock{nullptr};
    const platform::IPlatformAdapter* adapter{nullptr};
    core::MonitoringConfig config{};
    std::shared_ptr<core::RingBufferLogSink> log_sink;
    core::Logger* logger{nullptr};
};

[[nodiscard]] ExitCode handle_help(const CliContext& ctx);
[[nodiscard]] ExitCode handle_version(const CliContext& ctx);
[[nodiscard]] ExitCode handle_status(const CliContext& ctx);
[[nodiscard]] ExitCode handle_monitor(const CliContext& ctx);
[[nodiscard]] ExitCode handle_diagnose(const CliContext& ctx);
[[nodiscard]] ExitCode handle_logs(const CliContext& ctx);
[[nodiscard]] ExitCode handle_tiers(const CliContext& ctx);
[[nodiscard]] ExitCode handle_config(const CliContext& ctx);
[[nodiscard]] ExitCode handle_lifecycle(const CliContext& ctx, const std::string& action);
[[nodiscard]] ExitCode handle_placeholder(const CliContext& ctx, const std::string& command_name);

}  // namespace kernex::cli
