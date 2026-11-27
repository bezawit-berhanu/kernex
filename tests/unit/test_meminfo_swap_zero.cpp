#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::platform;

KX_TEST(meminfo_handles_zero_memtotal_without_div_by_zero) {
    const char* zero_total = "MemTotal: 0 kB\nMemAvailable: 0 kB\n";
    const auto m = parse_proc_meminfo(zero_total);
    KX_ASSERT_TRUE(m.total_bytes.valid());
    KX_ASSERT_FALSE(m.utilization_percent.valid());
}

KX_TEST_MAIN()
