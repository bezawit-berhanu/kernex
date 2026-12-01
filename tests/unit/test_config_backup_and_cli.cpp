#include "kernex/cli/router.hpp"
#include "kernex/core/clock.hpp"
#include "kernex/db/database.hpp"
#include "kernex/db/repositories.hpp"
#include "test_framework.hpp"

#include <filesystem>
#include <sstream>

using namespace kernex::cli;
using namespace kernex::core;
using namespace kernex::db;

KX_TEST(cli_config_set_creates_backup_requires_confirmation_and_supports_rollback) {
    const std::string tmp_db = "test_config_cli.db";
    std::filesystem::remove(tmp_db);

    FakeClock clock;
    std::ostringstream out;
    std::ostringstream err;

    CliContext ctx;
    ctx.out = &out;
    ctx.err = &err;
    ctx.clock = &clock;

    // Sensitive key without --yes must be refused
    KX_ASSERT_EQ(
        dispatch_command({"config", "set", "enable_remote_memory", "true", "--db", tmp_db}, ctx),
        ExitCode::permission_denied);

    // Non-sensitive key succeeds and records a backup
    KX_ASSERT_EQ(
        dispatch_command({"config", "set", "sampling_interval_ms", "3000", "--db", tmp_db, "--json"},
                         ctx),
        ExitCode::ok);
    KX_ASSERT_TRUE(out.str().find("\"updated\":true") != std::string::npos);

    out.str("");
    KX_ASSERT_EQ(dispatch_command({"config", "backups", "--db", tmp_db, "--json"}, ctx),
                 ExitCode::ok);
    KX_ASSERT_TRUE(out.str().find("\"backup_id\":\"bkp-") != std::string::npos);

    std::string bkp_id;
    {
        Database db;
        KX_ASSERT_TRUE(db.open(tmp_db).has_value());
        MetadataRepository repo(db, clock);
        const auto list = repo.list_config_backups(5);
        KX_ASSERT_TRUE(list.has_value());
        KX_ASSERT_EQ(list.value().size(), 1U);
        bkp_id = list.value()[0].backup_id;
    }

    out.str("");
    KX_ASSERT_EQ(
        dispatch_command({"config", "rollback", "--id", bkp_id, "--db", tmp_db, "--yes", "--json"},
                         ctx),
        ExitCode::ok);
    KX_ASSERT_TRUE(out.str().find("\"restored\":true") != std::string::npos);

    std::filesystem::remove(tmp_db);
}

KX_TEST_MAIN()
