#include "kernex/core/config.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(config_accepts_all_three_valid_policy_profiles) {
    for (const char* profile : {"conservative", "balanced", "capacity-focused"}) {
        MonitoringConfig cfg;
        cfg.policy_profile = profile;
        KX_ASSERT_TRUE(cfg.validate().has_value());
    }
}

KX_TEST_MAIN()
