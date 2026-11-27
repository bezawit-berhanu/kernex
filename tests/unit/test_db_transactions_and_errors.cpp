#include "kernex/core/clock.hpp"
#include "kernex/db/database.hpp"
#include "kernex/db/migrations.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::db;

KX_TEST(database_rejects_empty_path_and_rolls_back_failed_transaction) {
    Database db;
    KX_ASSERT_FALSE(db.open("").has_value());
    KX_ASSERT_FALSE(db.exec("SELECT 1;").has_value());

    FakeClock clock;
    KX_ASSERT_TRUE(db.open(":memory:").has_value());
    KX_ASSERT_TRUE(apply_migrations(db, clock).has_value());
    // Re-running migrations is idempotent
    KX_ASSERT_TRUE(apply_migrations(db, clock).has_value());

    const auto tx_res = db.in_transaction([](sqlite3*) -> Result<void> {
        return Result<void>::err(StatusCode::invalid_argument, "forced rollback", "test");
    });
    KX_ASSERT_FALSE(tx_res.has_value());
    KX_ASSERT_EQ(tx_res.status(), StatusCode::invalid_argument);
}

KX_TEST_MAIN()
