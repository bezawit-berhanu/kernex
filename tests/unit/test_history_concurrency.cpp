#include "kernex/monitor/history.hpp"
#include "test_framework.hpp"

#include <thread>
#include <vector>

using namespace kernex::core;
using namespace kernex::monitor;

KX_TEST(history_remains_bounded_under_concurrent_pushes) {
    MetricHistory hist(50);
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t) {
        threads.emplace_back([&hist, t]() {
            for (int i = 0; i < 100; ++i) {
                TelemetrySnapshot s;
                s.monotonic_ns = static_cast<std::uint64_t>(t * 1000 + i);
                s.valid = true;
                hist.push(s);
            }
        });
    }
    for (auto& th : threads) {
        th.join();
    }
    KX_ASSERT_EQ(hist.size(), 50U);
    KX_ASSERT_TRUE(hist.latest().has_value());
}

KX_TEST_MAIN()
