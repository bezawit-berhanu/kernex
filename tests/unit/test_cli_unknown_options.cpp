#include "kernex/cli/router.hpp"
#include "kernex/core/clock.hpp"
#include "kernex/platform/adapter.hpp"
#include "test_framework.hpp"

#include <sstream>

using namespace kernex::cli;
using namespace kernex::core;

KX_TEST(cli_commands_reject_unknown_flags) {
    FakeClock clock;
    const auto adapter = kernex::platform::create_host_platform_adapter();
    std::ostringstream out;
    std::ostringstream err;
    CliContext ctx;
    ctx.out = &out;
    ctx.err = &err;
    ctx.clock = &clock;
    ctx.adapter = adapter.get();

    KX_ASSERT_EQ(dispatch_command({"status", "--bogus"}, ctx), ExitCode::invalid_arguments);
    KX_ASSERT_EQ(dispatch_command({"diagnose", "--bogus"}, ctx), ExitCode::invalid_arguments);
    KX_ASSERT_EQ(dispatch_command({"logs", "--bogus"}, ctx), ExitCode::invalid_arguments);
}

KX_TEST_MAIN()
