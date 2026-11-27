#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(diskstats_ignores_loop_and_ram_devices_and_handles_empty) {
    const auto empty_d = parse_proc_diskstats("");
    KX_ASSERT_FALSE(empty_d.reads_completed.valid());

    const char* only_loop =
        "   7       0 loop0 500 0 1000 10 0 0 0 0 0 10 10\n"
        "   1       0 ram0  100 0 200  5  0 0 0 0 0 5  5\n";
    const auto loop_d = parse_proc_diskstats(only_loop);
    KX_ASSERT_FALSE(loop_d.reads_completed.valid());
}

KX_TEST_MAIN()
