#include "kernex/cli/router.hpp"
#include "kernex/core/clock.hpp"
#include "kernex/platform/adapter.hpp"
#include "test_framework.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>

using namespace kernex::cli;
using namespace kernex::core;

KX_TEST(cli_diagnose_exports_bundle_and_updates_db) {
    FakeClock clock;
    const auto adapter = kernex::platform::create_host_platform_adapter();
    auto sink = std::make_shared<RingBufferLogSink>(16);
    Logger logger(clock);
    logger.add_sink(sink);
    logger.info("auth", "KX-SEC-9", "token=secret_should_redact");

    const std::string tmp_bundle = "test_diag_bundle.json";
    const std::string tmp_db = "test_diag_cli.db";
    std::filesystem::remove(tmp_bundle);
    std::filesystem::remove(tmp_db);

    std::ostringstream out;
    std::ostringstream err;
    CliContext ctx;
    ctx.out = &out;
    ctx.err = &err;
    ctx.clock = &clock;
    ctx.adapter = adapter.get();
    ctx.log_sink = sink;
    ctx.logger = &logger;

    KX_ASSERT_EQ(
        dispatch_command({"diagnose", "--export", tmp_bundle, "--db", tmp_db, "--json"}, ctx),
        ExitCode::ok);
    KX_ASSERT_TRUE(std::filesystem::exists(tmp_bundle));
    KX_ASSERT_TRUE(std::filesystem::exists(tmp_db));

    std::string content;
    {
        std::ifstream ifs(tmp_bundle);
        content.assign((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    }
    KX_ASSERT_TRUE(content.find("secret_should_redact") == std::string::npos);
    KX_ASSERT_TRUE(content.find("\"database\",\"status\":\"healthy\"") != std::string::npos);

    std::filesystem::remove(tmp_bundle);
    std::filesystem::remove(tmp_db);
}

KX_TEST_MAIN()
