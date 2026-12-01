#include "kernex/cli/command.hpp"

#include "kernex/platform/systemd_service.hpp"

#include <filesystem>
#include <ostream>
#include <string>

#if !defined(_WIN32)
#include <unistd.h>
#endif

namespace kernex::cli {

namespace {

platform::InstallOptions detect_host_install_options(const std::vector<std::string>& args,
                                                      bool& invalid_flag) {
    platform::InstallOptions opts;
    invalid_flag = false;

#if defined(__linux__)
    std::error_code ec;
    opts.systemd_available = std::filesystem::exists("/run/systemd/system", ec);
    opts.is_privileged = (::geteuid() == 0);
#else
    opts.systemd_available = false;
    opts.is_privileged = false;
#endif

    for (std::size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--dry-run") {
            opts.dry_run = true;
        } else if (args[i] == "--yes" || args[i] == "--confirm") {
            opts.confirm = true;
        } else if (args[i] == "--bin" && i + 1 < args.size()) {
            opts.binary_path = args[++i];
        } else {
            invalid_flag = true;
            return opts;
        }
    }
    return opts;
}

ExitCode map_status_to_exit(core::StatusCode code) {
    switch (code) {
        case core::StatusCode::ok:
            return ExitCode::ok;
        case core::StatusCode::unsupported:
            return ExitCode::unsupported_platform;
        case core::StatusCode::permission_denied:
            return ExitCode::permission_denied;
        case core::StatusCode::invalid_argument:
        case core::StatusCode::not_found:
            return ExitCode::invalid_arguments;
        default:
            return ExitCode::internal_error;
    }
}

}  // namespace

ExitCode handle_lifecycle(const CliContext& ctx, const std::string& action) {
    if (ctx.out == nullptr) {
        return ExitCode::internal_error;
    }

    bool invalid_flag = false;
    const auto opts = detect_host_install_options(ctx.args, invalid_flag);
    if (invalid_flag) {
        if (ctx.err) {
            *ctx.err << "Unknown option for 'kernex " << action << "'\n";
        }
        return ExitCode::invalid_arguments;
    }

    platform::PosixCommandRunner runner;
    platform::SystemdServiceManager mgr(runner, opts);

    core::Result<void> res = core::Result<void>::ok();
    if (action == "install") {
        res = mgr.install(ctx.config);
    } else if (action == "uninstall") {
        res = mgr.uninstall();
    } else if (action == "start") {
        res = mgr.start();
    } else if (action == "stop") {
        res = mgr.stop();
    } else if (action == "restart") {
        res = mgr.restart();
    } else {
        return ExitCode::invalid_arguments;
    }

    if (!res) {
        if (ctx.json_output) {
            *ctx.out << "{\"action\":\"" << action << "\",\"ok\":false,\"error\":\""
                     << res.error().format() << "\"}\n";
        } else if (ctx.err) {
            *ctx.err << res.error().format() << '\n';
        }
        return map_status_to_exit(res.status());
    }

    if (ctx.json_output) {
        *ctx.out << "{\"action\":\"" << action << "\",\"ok\":true,\"dry_run\":"
                 << (opts.dry_run ? "true" : "false") << "}\n";
    } else {
        *ctx.out << "kernex " << action << (opts.dry_run ? " (dry-run)" : "") << " succeeded.\n";
    }
    return ExitCode::ok;
}

}  // namespace kernex::cli
