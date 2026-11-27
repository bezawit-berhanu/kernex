#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(meminfo_valid_fixture_parses_units_accurately) {
    const char* fixture =
        "MemTotal:       16384000 kB\n"
        "MemFree:         2048000 kB\n"
        "MemAvailable:    8192000 kB\n"
        "Buffers:          512000 kB\n"
        "Cached:          4096000 kB\n"
        "SwapTotal:       4194304 kB\n"
        "SwapFree:        4000000 kB\n";

    const auto m = parse_proc_meminfo(fixture, 999);
    KX_ASSERT_TRUE(m.total_bytes.valid());
    KX_ASSERT_EQ(m.total_bytes.value, 16384000ULL * 1024ULL);
    KX_ASSERT_TRUE(m.available_bytes.valid());
    KX_ASSERT_EQ(m.available_bytes.value, 8192000ULL * 1024ULL);
    KX_ASSERT_TRUE(m.used_bytes.valid());
    KX_ASSERT_EQ(m.used_bytes.value, 8192000ULL * 1024ULL);
    KX_ASSERT_NEAR(m.utilization_percent.value, 50.0, 1e-6);
    KX_ASSERT_EQ(m.total_bytes.monotonic_ns, 999ULL);
}

KX_TEST(meminfo_empty_or_malformed_returns_unavailable_never_zero) {
    const auto empty_m = parse_proc_meminfo("");
    KX_ASSERT_FALSE(empty_m.total_bytes.valid());
    KX_ASSERT_EQ(empty_m.total_bytes.status, StatusCode::unavailable);
    KX_ASSERT_FALSE(empty_m.utilization_percent.valid());

    const auto bad_m = parse_proc_meminfo("MemTotal: not_a_number kB\nMemAvailable: -5 kB\n");
    KX_ASSERT_FALSE(bad_m.total_bytes.valid());
    KX_ASSERT_EQ(bad_m.total_bytes.status, StatusCode::parse_error);
    KX_ASSERT_EQ(bad_m.available_bytes.status, StatusCode::parse_error);
    KX_ASSERT_FALSE(bad_m.utilization_percent.valid());
}

KX_TEST_MAIN()
