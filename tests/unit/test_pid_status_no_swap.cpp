#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(pid_status_without_vmswap_keeps_swap_unavailable) {
    const char* fixture = "Name:\tinit\nVmRSS:\t2048 kB\n";
    const auto p = parse_proc_pid_status(1, fixture);
    KX_ASSERT_EQ(p.access_status, StatusCode::ok);
    KX_ASSERT_TRUE(p.rss_bytes.valid());
    KX_ASSERT_FALSE(p.swap_bytes.valid());
}

KX_TEST_MAIN()
