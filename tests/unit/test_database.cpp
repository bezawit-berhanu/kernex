#include "kernex/core/clock.hpp"
#include "kernex/db/database.hpp"
#include "kernex/db/migrations.hpp"
#include "kernex/db/repositories.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::db;

KX_TEST(database_migrations_and_config_roundtrip) {
    FakeClock clock;
    Database db;
    KX_ASSERT_TRUE(db.open(":memory:").has_value());
    KX_ASSERT_TRUE(apply_migrations(db, clock).has_value());

    const auto ver = current_schema_version(db);
    KX_ASSERT_TRUE(ver.has_value());
    KX_ASSERT_EQ(ver.value(), 2U);

    MetadataRepository repo(db, clock);
    MonitoringConfig cfg;
    cfg.sampling_interval_ms = 1500;
    cfg.policy_profile = "balanced";
    KX_ASSERT_TRUE(repo.save_config(cfg).has_value());

    const auto loaded = repo.load_config();
    KX_ASSERT_TRUE(loaded.has_value());
    KX_ASSERT_TRUE(loaded.value().has_value());
    KX_ASSERT_EQ(loaded.value()->sampling_interval_ms, 1500ULL);
    KX_ASSERT_EQ(loaded.value()->policy_profile, "balanced");
}

KX_TEST(database_bounded_metric_history_and_log_sanitization) {
    FakeClock clock;
    Database db;
    KX_ASSERT_TRUE(db.open(":memory:").has_value());
    KX_ASSERT_TRUE(apply_migrations(db, clock).has_value());

    MetadataRepository repo(db, clock);
    for (int i = 1; i <= 5; ++i) {
        MetricHistoryRow row;
        row.wall_timestamp = clock.wall_now_iso8601();
        row.monotonic_ns = static_cast<std::uint64_t>(i) * std::uint64_t{1'000'000'000};
        row.sampling_interval_ms = 2000;
        row.source = "test";
        row.pressure_state = "normal";
        row.valid = true;
        KX_ASSERT_TRUE(repo.append_metric_sample(row, 3).has_value());
    }

    const auto rows = repo.recent_metric_samples(10);
    KX_ASSERT_TRUE(rows.has_value());
    KX_ASSERT_EQ(rows.value().size(), 3U);

    LogRecord rec{"2026-11-27T12:00:00.000Z", LogSeverity::warn, "auth", "KX-SEC-2",
                  "token=secret_abc", ""};
    KX_ASSERT_TRUE(repo.append_diagnostic_event(rec).has_value());
    const auto events = repo.recent_diagnostic_events(5);
    KX_ASSERT_TRUE(events.has_value());
    KX_ASSERT_EQ(events.value().size(), 1U);
    KX_ASSERT_TRUE(events.value()[0].message.find("secret_abc") == std::string::npos);
}

KX_TEST(database_peer_placeholder_crud_and_validation) {
    FakeClock clock;
    Database db;
    KX_ASSERT_TRUE(db.open(":memory:").has_value());
    KX_ASSERT_TRUE(apply_migrations(db, clock).has_value());

    MetadataRepository repo(db, clock);
    PeerPlaceholder bad;
    KX_ASSERT_FALSE(repo.upsert_peer_placeholder(bad).has_value());

    PeerPlaceholder peer;
    peer.peer_id = "lan-peer-01";
    peer.endpoint = "192.168.1.50:9443";
    peer.protocol_version = "0.1-draft";
    peer.trust_status = "pending";
    peer.quota_bytes = 2ULL << 30;
    peer.enabled = false;
    KX_ASSERT_TRUE(repo.upsert_peer_placeholder(peer).has_value());

    const auto peers = repo.list_peers();
    KX_ASSERT_TRUE(peers.has_value());
    KX_ASSERT_EQ(peers.value().size(), 1U);
    KX_ASSERT_EQ(peers.value()[0].peer_id, "lan-peer-01");

    KX_ASSERT_TRUE(repo.remove_peer("lan-peer-01").has_value());
    const auto after_remove = repo.list_peers();
    KX_ASSERT_TRUE(after_remove.has_value());
    KX_ASSERT_EQ(after_remove.value().size(), 0U);
}

KX_TEST_MAIN()
