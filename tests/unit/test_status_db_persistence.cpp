#include "kernex/cli/router.hpp"
#include "kernex/core/clock.hpp"
#include "kernex/db/database.hpp"
#include "kernex/db/repositories.hpp"
#include "kernex/platform/adapter.hpp"
#include "test_framework.hpp"

#include <filesystem>
#include <sstream>

using namespace kernex::cli;
using namespace kernex::core;
using namespace kernex::db;

KX_TEST(status_with_db_flag_persists_metric_history_row) {
    const std::string tmp_db = "test_status_persist.db";
    std::filesystem::remove(tmp_db);

    FakeClock clock;
    const auto adapter = kernex::platform::create_host_platform_adapter();
    std::ostringstream out;
    std::ostringstream err;

    CliContext ctx;
    ctx.out = &out;
    ctx.err = &err;
    ctx.clock = &clock;
    ctx.adapter = adapter.get();

    KX_ASSERT_EQ(dispatch_command({"status", "--db", tmp_db, "--json"}, ctx), ExitCode::ok);
    KX_ASSERT_TRUE(std::filesystem::exists(tmp_db));

    Database db;
    KX_ASSERT_TRUE(db.open(tmp_db).has_value());
    MetadataRepository repo(db, clock);
    const auto rows = repo.recent_metric_samples(5);
    KX_ASSERT_TRUE(rows.has_value());
    KX_ASSERT_EQ(rows.value().size(), 1U);

    db.close();
    std::filesystem::remove(tmp_db);
}

KX_TEST_MAIN()
