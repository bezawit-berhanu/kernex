#include "kernex/core/clock.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(format_epoch_ms_iso8601_zero_and_padding) {
    KX_ASSERT_EQ(format_epoch_ms_iso8601(0), "1970-01-01T00:00:00.000Z");
    KX_ASSERT_EQ(format_epoch_ms_iso8601(5), "1970-01-01T00:00:00.005Z");
}

KX_TEST_MAIN()
