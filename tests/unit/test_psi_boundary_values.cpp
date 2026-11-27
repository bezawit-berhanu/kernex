#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(psi_boundary_values_and_missing_full_line) {
    const char* zero_psi =
        "some avg10=0.00 avg60=0.00 avg300=0.00 total=0\n"
        "full avg10=100.00 avg60=100.00 avg300=100.00 total=999\n";
    const auto ok_psi = parse_proc_psi_memory(zero_psi);
    KX_ASSERT_EQ(ok_psi.availability, StatusCode::ok);
    KX_ASSERT_NEAR(ok_psi.full_avg10.value, 100.0, 1e-6);

    const char* partial_psi = "some avg10=1.00 avg60=1.00 avg300=1.00 total=10\n";
    const auto bad_psi = parse_proc_psi_memory(partial_psi);
    KX_ASSERT_EQ(bad_psi.availability, StatusCode::parse_error);
}

KX_TEST_MAIN()
