#include "kernex/cli/router.hpp"
#include "test_framework.hpp"

#include <sstream>

using namespace kernex::cli;

KX_TEST(router_empty_argv_prints_help_and_returns_ok) {
    std::ostringstream out;
    std::ostringstream err;
    CliContext ctx;
    ctx.out = &out;
    ctx.err = &err;
    KX_ASSERT_EQ(dispatch_command({}, ctx), ExitCode::ok);
    KX_ASSERT_TRUE(out.str().find("Usage:") != std::string::npos);
}

KX_TEST_MAIN()
