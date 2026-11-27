#include "kernex/core/config.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(default_config_is_valid_and_conservative) {
    MonitoringConfig cfg;
    KX_ASSERT_TRUE(cfg.validate().has_value());
    KX_ASSERT_EQ(cfg.policy_profile, "conservative");
}

KX_TEST(invalid_config_is_rejected) {
    MonitoringConfig cfg;
    cfg.sampling_interval_ms = 10;
    KX_ASSERT_FALSE(cfg.validate().has_value());

    cfg = MonitoringConfig{};
    cfg.util_high_pct = 50.0;
    cfg.util_elevated_pct = 80.0;
    KX_ASSERT_FALSE(cfg.validate().has_value());

    cfg = MonitoringConfig{};
    cfg.policy_profile = "unsafe-auto";
    KX_ASSERT_FALSE(cfg.validate().has_value());
}

KX_TEST_MAIN()
