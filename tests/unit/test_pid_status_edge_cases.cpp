#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(pid_status_handles_empty_and_missing_name) {
    const auto empty_p = parse_proc_pid_status(100, "");
    KX_ASSERT_EQ(empty_p.access_status, StatusCode::unavailable);

    const auto no_name = parse_proc_pid_status(101, "VmRSS: 1024 kB\n");
    KX_ASSERT_EQ(no_name.access_status, StatusCode::parse_error);
}

KX_TEST_MAIN()
