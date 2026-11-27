#include "kernex/cli/router.hpp"
#include "kernex/core/clock.hpp"
#include "kernex/platform/adapter.hpp"
#include "test_framework.hpp"

#include <sstream>

using namespace kernex::cli;
using namespace kernex::core;

KX_TEST(smoke_status_and_diagnose_json_output) {
    SystemClock clock;
    const auto adapter = kernex::platform::create_host_platform_adapter();
    auto sink = std::make_shared<RingBufferLogSink>(32);
    Logger logger(clock);
    logger.add_sink(sink);

    std::ostringstream out;
    std::ostringstream err;

    CliContext ctx;
    ctx.out = &out;
    ctx.err = &err;
    ctx.clock = &clock;
    ctx.adapter = adapter.get();
    ctx.log_sink = sink;
    ctx.logger = &logger;

    KX_ASSERT_EQ(dispatch_command({"status", "--json"}, ctx), ExitCode::ok);
    KX_ASSERT_TRUE(out.str().find("\"service_active\":false") != std::string::npos);
    KX_ASSERT_TRUE(out.str().find("\"diagnosis\":") != std::string::npos);

    out.str("");
    KX_ASSERT_EQ(dispatch_command({"diagnose", "--json"}, ctx), ExitCode::ok);
    KX_ASSERT_TRUE(out.str().find("\"health_checks\":") != std::string::npos);
}

KX_TEST_MAIN()
