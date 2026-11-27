#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::platform;

KX_TEST(diskstats_sums_multiple_real_block_devices) {
    const char* multi =
        " 259 0 nvme0n1 10 0 100 50 20 0 200 60 1 110 110\n"
        "   8 0 sda     30 0 300 70 40 0 400 80 2 150 150\n";
    const auto d = parse_proc_diskstats(multi);
    KX_ASSERT_EQ(d.reads_completed.value, 40ULL);
    KX_ASSERT_EQ(d.writes_completed.value, 60ULL);
    KX_ASSERT_EQ(d.io_time_ms.value, 260ULL);
}

KX_TEST_MAIN()
