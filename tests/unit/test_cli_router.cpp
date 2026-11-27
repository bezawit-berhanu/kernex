#include "kernex/cli/router.hpp"
#include "kernex/core/clock.hpp"
#include "kernex/platform/adapter.hpp"
#include "test_framework.hpp"

#include <sstream>

using namespace kernex::cli;
using namespace kernex::core;

KX_TEST(cli_router_handles_help_version_placeholders_and_invalid_commands) {
    FakeClock clock;
    const auto adapter = kernex::platform::create_host_platform_adapter();
    std::ostringstream out;
    std::ostringstream err;

    CliContext ctx;
    ctx.out = &out;
    ctx.err = &err;
    ctx.clock = &clock;
    ctx.adapter = adapter.get();

    KX_ASSERT_EQ(dispatch_command({"help"}, ctx), ExitCode::ok);
    KX_ASSERT_TRUE(out.str().find("KERNEX") != std::string::npos);

    out.str("");
    KX_ASSERT_EQ(dispatch_command({"--version", "--json"}, ctx), ExitCode::ok);
    KX_ASSERT_TRUE(out.str().find("\"version\":") != std::string::npos);

    out.str("");
    KX_ASSERT_EQ(dispatch_command({"peer"}, ctx), ExitCode::unsupported_platform);

    err.str("");
    KX_ASSERT_EQ(dispatch_command({"unknown-cmd"}, ctx), ExitCode::invalid_arguments);
    KX_ASSERT_TRUE(err.str().find("Unknown command") != std::string::npos);
}

KX_TEST_MAIN()
