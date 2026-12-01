#include "kernex/core/config.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(config_set_key_validates_and_rejects_invalid_values) {
    MonitoringConfig cfg;
    KX_ASSERT_EQ(cfg.schema_version, 2U);

    KX_ASSERT_TRUE(cfg.set_key("sampling_interval_ms", "1500").has_value());
    KX_ASSERT_EQ(cfg.get_key("sampling_interval_ms").value(), "1500");

    KX_ASSERT_TRUE(cfg.set_key("max_local_memory_budget_mb", "1024").has_value());
    KX_ASSERT_EQ(cfg.max_local_memory_budget_mb, 1024ULL);

    KX_ASSERT_TRUE(cfg.set_key("enable_local_compression", "true").has_value());
    KX_ASSERT_TRUE(cfg.enable_local_compression);

    // Invalid values must be rejected without mutating cfg
    KX_ASSERT_FALSE(cfg.set_key("sampling_interval_ms", "10").has_value());
    KX_ASSERT_EQ(cfg.sampling_interval_ms, 1500ULL);

    KX_ASSERT_FALSE(cfg.set_key("max_local_memory_budget_mb", "8").has_value());
    KX_ASSERT_FALSE(cfg.set_key("unknown_key", "123").has_value());
    KX_ASSERT_FALSE(cfg.set_key("enable_remote_memory", "maybe").has_value());
}

KX_TEST_MAIN()
