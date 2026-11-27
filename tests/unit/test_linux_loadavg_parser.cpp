#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(loadavg_valid_and_malformed_parsing) {
    const auto la = parse_proc_loadavg("1.25 0.90 0.45 3/512 9999\n", 100);
    KX_ASSERT_TRUE(la.load_1m.valid());
    KX_ASSERT_NEAR(la.load_1m.value, 1.25, 1e-6);
    KX_ASSERT_NEAR(la.load_5m.value, 0.90, 1e-6);
    KX_ASSERT_NEAR(la.load_15m.value, 0.45, 1e-6);
    KX_ASSERT_EQ(la.runnable_threads.value, 3U);
    KX_ASSERT_EQ(la.total_threads.value, 512U);

    const auto bad = parse_proc_loadavg("invalid loadavg");
    KX_ASSERT_FALSE(bad.load_1m.valid());
    KX_ASSERT_EQ(bad.load_1m.status, StatusCode::parse_error);
}

KX_TEST_MAIN()
