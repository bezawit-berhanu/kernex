#include "kernex/core/config.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(config_to_json_and_boundary_validation) {
    MonitoringConfig cfg;
    const std::string json = cfg.to_json();
    KX_ASSERT_TRUE(json.find("\"schema_version\":2") != std::string::npos);
    KX_ASSERT_TRUE(json.find("\"policy_profile\":\"conservative\"") != std::string::npos);

    cfg.history_capacity = 0;
    KX_ASSERT_FALSE(cfg.validate().has_value());

    cfg = MonitoringConfig{};
    cfg.stale_threshold_ms = 500;
    cfg.sampling_interval_ms = 2000;
    KX_ASSERT_FALSE(cfg.validate().has_value());
}

KX_TEST_MAIN()
