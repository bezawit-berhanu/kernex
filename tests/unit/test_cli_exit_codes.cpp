#include "kernex/cli/exit_codes.hpp"
#include "test_framework.hpp"

using namespace kernex::cli;

KX_TEST(exit_codes_have_distinct_documented_integers) {
    KX_ASSERT_EQ(to_int(ExitCode::ok), 0);
    KX_ASSERT_EQ(to_int(ExitCode::invalid_arguments), 2);
    KX_ASSERT_EQ(to_int(ExitCode::permission_denied), 3);
    KX_ASSERT_EQ(to_int(ExitCode::service_unavailable), 4);
    KX_ASSERT_EQ(to_int(ExitCode::unsupported_platform), 5);
    KX_ASSERT_EQ(to_int(ExitCode::incompatible_peer), 6);
    KX_ASSERT_EQ(to_int(ExitCode::internal_error), 10);
}

KX_TEST_MAIN()
