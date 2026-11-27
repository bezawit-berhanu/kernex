#include "kernex/core/clock.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(fake_clock_monotonic_and_iso8601) {
    FakeClock clock(1'000'000'000ULL, 1795770000123LL);
    KX_ASSERT_EQ(clock.monotonic_now_ns(), 1'000'000'000ULL);
    clock.advance_ms(2500);
    KX_ASSERT_EQ(clock.monotonic_now_ns(), 3'500'000'000ULL);
    KX_ASSERT_EQ(clock.wall_now_epoch_ms(), 1795770002623LL);

    const std::string iso = clock.wall_now_iso8601();
    KX_ASSERT_TRUE(iso.size() == 24);
    KX_ASSERT_TRUE(iso.back() == 'Z');
}

KX_TEST(system_clock_monotonic_non_decreasing) {
    SystemClock clock;
    const auto t1 = clock.monotonic_now_ns();
    const auto t2 = clock.monotonic_now_ns();
    KX_ASSERT_TRUE(t2 >= t1);
}

KX_TEST_MAIN()
