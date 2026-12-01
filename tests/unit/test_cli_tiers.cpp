#include "kernex/cli/router.hpp"
#include "kernex/core/clock.hpp"
#include "kernex/platform/adapter.hpp"
#include "test_framework.hpp"

#include <sstream>

using namespace kernex::cli;
using namespace kernex::core;

KX_TEST(cli_tiers_reports_each_tier_separately_in_text_and_json) {
    FakeClock clock;
    const auto adapter = kernex::platform::create_host_platform_adapter();
    std::ostringstream out;
    std::ostringstream err;

    CliContext ctx;
    ctx.out = &out;
    ctx.err = &err;
    ctx.clock = &clock;
    ctx.adapter = adapter.get();

    KX_ASSERT_EQ(dispatch_command({"tiers"}, ctx), ExitCode::ok);
    KX_ASSERT_TRUE(out.str().find("Physical RAM") != std::string::npos);
    KX_ASSERT_TRUE(out.str().find("remote_memory") != std::string::npos);

    out.str("");
    KX_ASSERT_EQ(dispatch_command({"tiers", "--json"}, ctx), ExitCode::ok);
    KX_ASSERT_TRUE(out.str().find("\"tiers\":[") != std::string::npos);
    KX_ASSERT_TRUE(out.str().find("\"is_local\":false") != std::string::npos);
}

KX_TEST_MAIN()
