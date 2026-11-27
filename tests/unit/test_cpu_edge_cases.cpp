#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(cpu_delta_handles_zero_delta_and_malformed_stat) {
    const auto empty_res = parse_proc_stat_cpu("");
    KX_ASSERT_FALSE(empty_res.has_value());
    KX_ASSERT_EQ(empty_res.status(), StatusCode::unavailable);

    const auto bad_res = parse_proc_stat_cpu("intr 123 456\n");
    KX_ASSERT_FALSE(bad_res.has_value());
    KX_ASSERT_EQ(bad_res.status(), StatusCode::parse_error);

    RawCpuTimes t;
    t.user = 100;
    t.idle = 200;
    t.core_count = 4;
    const auto same = compute_cpu_delta(t, t);
    KX_ASSERT_FALSE(same.utilization_percent.valid());
    KX_ASSERT_EQ(same.core_count.value, 4U);
}

KX_TEST_MAIN()
