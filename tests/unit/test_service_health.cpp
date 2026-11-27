#include "kernex/service/health.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::service;

KX_TEST(service_health_transitions_to_degraded_and_recovers) {
    ServiceHealthTracker tracker;
    tracker.mark_running(1234, 1'000'000'000ULL);
    KX_ASSERT_EQ(tracker.status(6'000'000'000ULL).state, ServiceState::running);
    KX_ASSERT_EQ(tracker.status(6'000'000'000ULL).uptime_seconds, 5ULL);

    tracker.record_sample_result(false, "t1");
    tracker.record_sample_result(false, "t2");
    KX_ASSERT_EQ(tracker.status(7'000'000'000ULL).state, ServiceState::running);
    tracker.record_sample_result(false, "t3");
    KX_ASSERT_EQ(tracker.status(8'000'000'000ULL).state, ServiceState::degraded);

    tracker.record_sample_result(true, "t4");
    KX_ASSERT_EQ(tracker.status(9'000'000'000ULL).state, ServiceState::running);

    tracker.mark_stopped();
    KX_ASSERT_EQ(tracker.status(10'000'000'000ULL).state, ServiceState::stopped);
}

KX_TEST_MAIN()
