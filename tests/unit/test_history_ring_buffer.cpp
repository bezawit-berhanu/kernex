#include "kernex/monitor/history.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::monitor;

KX_TEST(history_ring_buffer_bounds_memory_and_checks_staleness) {
    MetricHistory hist(3);
    for (int i = 1; i <= 5; ++i) {
        TelemetrySnapshot s;
        s.monotonic_ns = static_cast<std::uint64_t>(i) * std::uint64_t{1'000'000'000};
        s.valid = true;
        hist.push(s);
    }

    KX_ASSERT_EQ(hist.size(), 3U);
    const auto recent = hist.recent(10);
    KX_ASSERT_EQ(recent.size(), 3U);
    KX_ASSERT_EQ(recent.front().monotonic_ns, 3'000'000'000ULL);
    KX_ASSERT_EQ(recent.back().monotonic_ns, 5'000'000'000ULL);

    KX_ASSERT_FALSE(hist.is_latest_stale(5'500'000'000ULL, 1000));
    KX_ASSERT_TRUE(hist.is_latest_stale(7'000'000'000ULL, 1000));
}

KX_TEST_MAIN()
