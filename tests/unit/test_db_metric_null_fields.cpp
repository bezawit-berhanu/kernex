#include "kernex/core/clock.hpp"
#include "kernex/db/database.hpp"
#include "kernex/db/migrations.hpp"
#include "kernex/db/repositories.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::db;

KX_TEST(database_preserves_null_optional_metrics_without_zero_fabrication) {
    FakeClock clock;
    Database db;
    KX_ASSERT_TRUE(db.open(":memory:").has_value());
    KX_ASSERT_TRUE(apply_migrations(db, clock).has_value());

    MetadataRepository repo(db, clock);
    MetricHistoryRow row;
    row.wall_timestamp = clock.wall_now_iso8601();
    row.monotonic_ns = 100;
    row.sampling_interval_ms = 2000;
    row.source = "test";
    row.pressure_state = "unknown";
    row.valid = false;
    KX_ASSERT_TRUE(repo.append_metric_sample(row, 10).has_value());

    const auto rows = repo.recent_metric_samples(1);
    KX_ASSERT_TRUE(rows.has_value());
    KX_ASSERT_EQ(rows.value().size(), 1U);
    KX_ASSERT_FALSE(rows.value()[0].mem_total_bytes.has_value());
    KX_ASSERT_FALSE(rows.value()[0].psi_some_avg10.has_value());
}

KX_TEST_MAIN()
