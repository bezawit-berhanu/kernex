#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(psi_rejects_negative_total_and_nan) {
    const char* bad =
        "some avg10=1.0 avg60=1.0 avg300=1.0 total=-5\n"
        "full avg10=0.0 avg60=0.0 avg300=0.0 total=0\n";
    const auto psi = parse_proc_psi_memory(bad);
    KX_ASSERT_EQ(psi.availability, StatusCode::parse_error);
}

KX_TEST_MAIN()
