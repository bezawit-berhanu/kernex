#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(proc_stat_cpu_delta_calculation) {
    const char* s1 =
        "cpu  100 0 50 800 50 0 0 0 0 0\n"
        "cpu0 50 0 25 400 25 0 0 0 0 0\n"
        "cpu1 50 0 25 400 25 0 0 0 0 0\n";
    const char* s2 =
        "cpu  150 0 75 900 75 0 0 0 0 0\n"
        "cpu0 75 0 38 450 37 0 0 0 0 0\n"
        "cpu1 75 0 37 450 38 0 0 0 0 0\n";

    const auto r1 = parse_proc_stat_cpu(s1);
    const auto r2 = parse_proc_stat_cpu(s2);
    KX_ASSERT_TRUE(r1.has_value());
    KX_ASSERT_TRUE(r2.has_value());
    KX_ASSERT_EQ(r2.value().core_count, 2U);

    const auto cpu = compute_cpu_delta(r1.value(), r2.value(), 777);
    KX_ASSERT_TRUE(cpu.utilization_percent.valid());
    // Total delta = 200, idle_all delta = 100 + 25 = 125 -> busy = 75 -> 37.5%
    KX_ASSERT_NEAR(cpu.utilization_percent.value, 37.5, 1e-6);
    KX_ASSERT_NEAR(cpu.iowait_percent.value, 12.5, 1e-6);
}

KX_TEST(proc_diskstats_and_pid_status) {
    const char* disk_fixture =
        "   8       0 sda 100 0 2000 500 50 0 1000 300 2 800 800\n"
        "   7       0 loop0 999 0 999 0 0 0 0 0 0 0 0\n";
    const auto disk = parse_proc_diskstats(disk_fixture, 123);
    KX_ASSERT_TRUE(disk.reads_completed.valid());
    KX_ASSERT_EQ(disk.reads_completed.value, 100ULL);
    KX_ASSERT_EQ(disk.writes_completed.value, 50ULL);
    KX_ASSERT_EQ(disk.io_time_ms.value, 800ULL);

    const char* pid_fixture =
        "Name:\tpython3\n"
        "VmSize:\t  512000 kB\n"
        "VmRSS:\t  128000 kB\n"
        "VmSwap:\t    1024 kB\n";
    const auto p = parse_proc_pid_status(4242, pid_fixture, 123);
    KX_ASSERT_EQ(p.access_status, StatusCode::ok);
    KX_ASSERT_EQ(p.pid, 4242);
    KX_ASSERT_EQ(p.name, "python3");
    KX_ASSERT_EQ(p.rss_bytes.value, 128000ULL * 1024ULL);
    KX_ASSERT_EQ(p.swap_bytes.value, 1024ULL * 1024ULL);
}

KX_TEST_MAIN()
