#include "kernex/core/clock.hpp"
#include "kernex/db/database.hpp"
#include "kernex/db/migrations.hpp"
#include "kernex/db/repositories.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::db;

KX_TEST(database_v2_migration_persists_budgets_benchmarks_and_backups) {
    FakeClock clock;
    Database db;
    KX_ASSERT_TRUE(db.open(":memory:").has_value());
    KX_ASSERT_TRUE(apply_migrations(db, clock).has_value());

    const auto ver = current_schema_version(db);
    KX_ASSERT_TRUE(ver.has_value());
    KX_ASSERT_EQ(ver.value(), 2U);

    MetadataRepository repo(db, clock);
    MonitoringConfig cfg;
    cfg.max_local_memory_budget_mb = 2048;
    cfg.retention_metric_rows = 500;
    cfg.enable_local_compression = true;
    KX_ASSERT_TRUE(repo.save_config(cfg).has_value());

    const auto loaded = repo.load_config();
    KX_ASSERT_TRUE(loaded.has_value());
    KX_ASSERT_TRUE(loaded.value().has_value());
    KX_ASSERT_EQ(loaded.value()->max_local_memory_budget_mb, 2048ULL);
    KX_ASSERT_EQ(loaded.value()->retention_metric_rows, 500U);
    KX_ASSERT_TRUE(loaded.value()->enable_local_compression);

    BenchmarkRecord bench;
    bench.run_id = "run-001";
    bench.workload_id = "synthetic-4k";
    bench.environment_json = "{\"os\":\"linux\"}";
    bench.config_json = cfg.to_json();
    bench.median_latency_us = 12.5;
    bench.throughput_mb_s = 450.0;
    bench.status = "completed";
    KX_ASSERT_TRUE(repo.save_benchmark_record(bench).has_value());
    KX_ASSERT_EQ(repo.list_benchmark_records(10).value().size(), 1U);

    ConfigBackupRecord bkp{"bkp-1", 2, cfg.to_json(), "test", "2026-12-01T00:00:00Z"};
    KX_ASSERT_TRUE(repo.save_config_backup(bkp).has_value());
    KX_ASSERT_EQ(repo.list_config_backups(10).value().size(), 1U);
    KX_ASSERT_TRUE(repo.load_config_backup("bkp-1").value().has_value());
}

KX_TEST_MAIN()
