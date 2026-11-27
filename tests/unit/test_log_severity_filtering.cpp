#include "kernex/core/clock.hpp"
#include "kernex/core/logging.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(logger_filters_below_min_severity) {
    FakeClock clock;
    auto sink = std::make_shared<RingBufferLogSink>(16);
    Logger logger(clock, LogSeverity::warn);
    logger.add_sink(sink);

    logger.log(LogSeverity::debug, "core", "D1", "ignored");
    logger.info("core", "I1", "ignored");
    logger.warn("core", "W1", "kept");
    logger.error("core", "E1", "kept");

    const auto logs = sink->snapshot();
    KX_ASSERT_EQ(logs.size(), 2U);
    KX_ASSERT_EQ(logs[0].event_id, "W1");
    KX_ASSERT_EQ(logs[1].event_id, "E1");
}

KX_TEST_MAIN()
