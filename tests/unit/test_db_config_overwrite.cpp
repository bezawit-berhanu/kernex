#include "kernex/core/clock.hpp"
#include "kernex/db/database.hpp"
#include "kernex/db/migrations.hpp"
#include "kernex/db/repositories.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::db;

KX_TEST(database_config_upsert_overwrites_singleton_row) {
    FakeClock clock;
    Database db;
    KX_ASSERT_TRUE(db.open(":memory:").has_value());
    KX_ASSERT_TRUE(apply_migrations(db, clock).has_value());

    MetadataRepository repo(db, clock);
    MonitoringConfig cfg;
    cfg.sampling_interval_ms = 1000;
    KX_ASSERT_TRUE(repo.save_config(cfg).has_value());

    cfg.sampling_interval_ms = 5000;
    KX_ASSERT_TRUE(repo.save_config(cfg).has_value());

    const auto loaded = repo.load_config();
    KX_ASSERT_TRUE(loaded.has_value());
    KX_ASSERT_EQ(loaded.value()->sampling_interval_ms, 5000ULL);
}

KX_TEST_MAIN()
