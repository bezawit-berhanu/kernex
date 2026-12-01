#include "kernex/cli/command.hpp"

#include "kernex/core/version.hpp"

#include <ostream>

namespace kernex::cli {

ExitCode handle_help(const CliContext& ctx) {
    if (ctx.out == nullptr) {
        return ExitCode::ok;
    }
    *ctx.out << R"(KERNEX - Kernel-aware Networked Memory Extension System

Usage:
  kernex <command> [options]

Implemented Commands (Sprints 1-3):
  help, --help, -h         Show this help message and command availability
  version, --version, -v   Show build metadata and SRS baseline version
  status [--db PATH] [--json]
                           Show host memory, PSI, local tiers, and diagnosis
  monitor [--samples N] [--interval MS] [--json]
                           Collect and display live monitoring samples
  diagnose [--export PATH] [--db PATH] [--json]
                           Run health checks, diagnosis, and opt-in bundle export
  logs [--limit N] [--db PATH] [--json]
                           Show recent sanitized structured log records
  tiers [--json]           Show local memory tier inventory (RAM, compressed, swap, remote)
  config <show|set|backups|rollback> [options]
                           Inspect, validate, back up, or roll back configuration
  install / uninstall [--dry-run] [--yes]
                           Install or remove systemd service unit safely
  start / stop / restart   Manage the kernexd service lifecycle

Planned Commands (Sprints 4-6):
  init                     Initialize local configuration and metadata store (Sprint 3+)
  peer                     Register, list, and drain remote peers (Sprint 4)
  benchmark                Run comparative memory-tier benchmarks (Sprint 6)

Exit Codes:
  0  Success
  2  Invalid arguments or unknown command
  3  Permission denied
  4  Service unavailable
  5  Unsupported platform or planned command
)";
    return ExitCode::ok;
}

ExitCode handle_version(const CliContext& ctx) {
    if (ctx.out == nullptr) {
        return ExitCode::ok;
    }
    const auto meta = core::get_build_metadata();
    if (ctx.json_output) {
        *ctx.out << "{\"version\":\"" << meta.version << "\",\"git_commit\":\"" << meta.git_commit
                 << "\",\"build_type\":\"" << meta.build_type << "\",\"target_os\":\""
                 << meta.target_os << "\",\"target_arch\":\"" << meta.target_arch
                 << "\",\"compiler\":\"" << meta.compiler << "\",\"srs_baseline\":\""
                 << meta.srs_baseline << "\",\"protocol_version\":\"" << meta.protocol_version
                 << "\"}\n";
    } else {
        *ctx.out << "kernex " << meta.version << " (" << meta.target_os << "/" << meta.target_arch
                 << ", " << meta.compiler << ", " << meta.build_type << ")\n"
                 << "  git_commit:       " << meta.git_commit << '\n'
                 << "  srs_baseline:     " << meta.srs_baseline << '\n'
                 << "  protocol_version: " << meta.protocol_version << '\n';
    }
    return ExitCode::ok;
}

}  // namespace kernex::cli
