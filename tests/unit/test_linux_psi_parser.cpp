#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(psi_valid_fixture) {
    const char* fixture =
        "some avg10=12.50 avg60=8.25 avg300=3.10 total=1234567\n"
        "full avg10=2.00 avg60=1.50 avg300=0.50 total=98765\n";

    const auto psi = parse_proc_psi_memory(fixture, 555);
    KX_ASSERT_EQ(psi.availability, StatusCode::ok);
    KX_ASSERT_TRUE(psi.some_avg10.valid());
    KX_ASSERT_NEAR(psi.some_avg10.value, 12.50, 1e-6);
    KX_ASSERT_NEAR(psi.full_avg10.value, 2.00, 1e-6);
    KX_ASSERT_EQ(psi.some_total_us.value, 1234567ULL);
    KX_ASSERT_EQ(psi.full_total_us.value, 98765ULL);
}

KX_TEST(psi_empty_and_malformed_inputs) {
    const auto empty_psi = parse_proc_psi_memory("");
    KX_ASSERT_EQ(empty_psi.availability, StatusCode::unavailable);

    const auto bad_psi = parse_proc_psi_memory("some avg10=999.0 avg60=0 avg300=0 total=1\n");
    KX_ASSERT_EQ(bad_psi.availability, StatusCode::parse_error);
    KX_ASSERT_FALSE(bad_psi.some_avg10.valid());
}

KX_TEST_MAIN()
