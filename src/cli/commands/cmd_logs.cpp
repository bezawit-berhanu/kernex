#include "kernex/cli/command.hpp"

#include "kernex/db/database.hpp"
#include "kernex/db/migrations.hpp"
#include "kernex/db/repositories.hpp"

#include <algorithm>
#include <cstdlib>
#include <ostream>
#include <string>

namespace kernex::cli {

ExitCode handle_logs(const CliContext& ctx) {
    if (ctx.out == nullptr) {
        return ExitCode::internal_error;
    }

    std::size_t limit = 50;
    std::string db_path;
    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        if (ctx.args[i] == "--limit" && i + 1 < ctx.args.size()) {
            const long v = std::strtol(ctx.args[++i].c_str(), nullptr, 10);
            if (v <= 0 || v > 10000) {
                if (ctx.err) {
                    *ctx.err << "Invalid --limit value (must be 1..10000)\n";
                }
                return ExitCode::invalid_arguments;
            }
            limit = static_cast<std::size_t>(v);
        } else if (ctx.args[i] == "--db" && i + 1 < ctx.args.size()) {
            db_path = ctx.args[++i];
        } else {
            if (ctx.err) {
                *ctx.err << "Unknown logs option: " << ctx.args[i] << '\n';
            }
            return ExitCode::invalid_arguments;
        }
    }

    std::vector<core::LogRecord> records;
    if (!db_path.empty() && ctx.clock != nullptr) {
        db::Database db;
        if (db.open(db_path) && db::apply_migrations(db, *ctx.clock)) {
            db::MetadataRepository repo(db, *ctx.clock);
            auto res = repo.recent_diagnostic_events(limit);
            if (res) {
                records = std::move(res.value());
            }
        }
    } else if (ctx.log_sink) {
        records = ctx.log_sink->snapshot();
    }

    if (records.size() > limit) {
        records.erase(records.begin(),
                      records.end() - static_cast<std::ptrdiff_t>(limit));
    }

    if (ctx.json_output) {
        *ctx.out << "[";
        for (std::size_t i = 0; i < records.size(); ++i) {
            if (i > 0) {
                *ctx.out << ',';
            }
            *ctx.out << records[i].to_json();
        }
        *ctx.out << "]\n";
    } else if (records.empty()) {
        *ctx.out << "No structured log records in current session.\n";
    } else {
        for (const auto& rec : records) {
            *ctx.out << rec.to_line() << '\n';
        }
    }
    return ExitCode::ok;
}

}  // namespace kernex::cli
