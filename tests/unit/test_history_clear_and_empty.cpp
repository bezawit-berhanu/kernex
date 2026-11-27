#include "kernex/monitor/history.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::monitor;

KX_TEST(history_empty_and_clear_behavior) {
    MetricHistory hist(5);
    KX_ASSERT_FALSE(hist.latest().has_value());
    KX_ASSERT_TRUE(hist.recent(5).empty());
    KX_ASSERT_TRUE(hist.is_latest_stale(1000, 100));

    TelemetrySnapshot s;
    s.valid = true;
    hist.push(s);
    KX_ASSERT_EQ(hist.size(), 1U);
    hist.clear();
    KX_ASSERT_EQ(hist.size(), 0U);
    KX_ASSERT_FALSE(hist.latest().has_value());
}

KX_TEST_MAIN()
