#include "kernex/core/clock.hpp"
#include "kernex/core/logging.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(logger_redacts_secrets_and_bounds_ring_buffer) {
    FakeClock clock;
    auto sink = std::make_shared<RingBufferLogSink>(3);
    Logger logger(clock, LogSeverity::info);
    logger.add_sink(sink);

    logger.info("auth", "KX-SEC-1", "Connecting with token=supersecret123 password=my_pw",
                "page_payload=deadbeef");

    const auto logs = sink->snapshot();
    KX_ASSERT_EQ(logs.size(), 1U);
    KX_ASSERT_TRUE(logs[0].message.find("supersecret123") == std::string::npos);
    KX_ASSERT_TRUE(logs[0].message.find("my_pw") == std::string::npos);
    KX_ASSERT_TRUE(logs[0].message.find("[REDACTED]") != std::string::npos);
    KX_ASSERT_TRUE(logs[0].sanitized_context.find("deadbeef") == std::string::npos);

    logger.info("core", "KX-1", "m2");
    logger.info("core", "KX-2", "m3");
    logger.info("core", "KX-3", "m4");
    KX_ASSERT_EQ(sink->size(), 3U);
    KX_ASSERT_EQ(sink->snapshot().front().event_id, "KX-1");
}

KX_TEST_MAIN()
