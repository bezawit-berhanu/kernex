#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(loadavg_rejects_negative_values_and_empty) {
    KX_ASSERT_FALSE(parse_proc_loadavg("").load_1m.valid());
    const auto neg = parse_proc_loadavg("-1.0 0.5 0.2 1/10 5");
    KX_ASSERT_EQ(neg.load_1m.status, StatusCode::parse_error);
}

KX_TEST_MAIN()
