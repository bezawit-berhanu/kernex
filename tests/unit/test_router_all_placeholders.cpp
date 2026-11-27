#include "kernex/cli/router.hpp"
#include "test_framework.hpp"

#include <sstream>
#include <vector>

using namespace kernex::cli;

KX_TEST(router_handles_all_planned_placeholders_consistently) {
    const std::vector<std::string> planned = {
        "init", "install", "uninstall", "start", "stop", "restart", "config", "peer", "benchmark"};

    for (const auto& cmd : planned) {
        std::ostringstream out;
        std::ostringstream err;
        CliContext ctx;
        ctx.out = &out;
        ctx.err = &err;

        KX_ASSERT_EQ(dispatch_command({cmd, "--json"}, ctx), ExitCode::unsupported_platform);
        KX_ASSERT_TRUE(out.str().find("\"status\":\"unsupported\"") != std::string::npos);
    }
}

KX_TEST_MAIN()
