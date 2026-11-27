#include "kernex/cli/router.hpp"
#include "kernex/core/clock.hpp"
#include "kernex/platform/adapter.hpp"
#include "test_framework.hpp"

#include <sstream>

using namespace kernex::cli;
using namespace kernex::core;

KX_TEST(cli_monitor_validates_bounds_and_runs_single_sample) {
    FakeClock clock;
    const auto adapter = kernex::platform::create_host_platform_adapter();
    std::ostringstream out;
    std::ostringstream err;

    CliContext ctx;
    ctx.out = &out;
    ctx.err = &err;
    ctx.clock = &clock;
    ctx.adapter = adapter.get();

    KX_ASSERT_EQ(dispatch_command({"monitor", "--samples", "0"}, ctx), ExitCode::invalid_arguments);
    KX_ASSERT_EQ(dispatch_command({"monitor", "--interval", "10"}, ctx),
                 ExitCode::invalid_arguments);
    KX_ASSERT_EQ(dispatch_command({"monitor", "--samples", "1", "--interval", "50", "--json"}, ctx),
                 ExitCode::ok);
    KX_ASSERT_TRUE(out.str().find("\"diagnosis\":") != std::string::npos);
}

KX_TEST(cli_logs_respects_limit_and_json_flag) {
    FakeClock clock;
    auto sink = std::make_shared<RingBufferLogSink>(16);
    Logger logger(clock);
    logger.add_sink(sink);
    logger.info("cli", "KX-CLI-1", "first");
    logger.info("cli", "KX-CLI-2", "second");

    std::ostringstream out;
    std::ostringstream err;
    CliContext ctx;
    ctx.out = &out;
    ctx.err = &err;
    ctx.clock = &clock;
    ctx.log_sink = sink;

    KX_ASSERT_EQ(dispatch_command({"logs", "--limit", "1", "--json"}, ctx), ExitCode::ok);
    KX_ASSERT_TRUE(out.str().find("KX-CLI-2") != std::string::npos);
    KX_ASSERT_TRUE(out.str().find("KX-CLI-1") == std::string::npos);
}

KX_TEST_MAIN()
