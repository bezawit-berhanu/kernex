#include "kernex/core/error.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(error_info_formats_with_and_without_source) {
    ErrorInfo e1{StatusCode::io_error, "read failed", "/proc/meminfo"};
    KX_ASSERT_EQ(e1.format(), "[io_error] (/proc/meminfo) read failed");

    ErrorInfo e2{StatusCode::unsupported, "no psi", ""};
    KX_ASSERT_EQ(e2.format(), "[unsupported] no psi");
}

KX_TEST_MAIN()
