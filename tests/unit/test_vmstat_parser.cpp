#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(vmstat_valid_and_malformed_parsing) {
    const char* valid_vm =
        "nr_free_pages 1000\n"
        "pswpin 42\n"
        "pswpout 84\n"
        "pgfault 500000\n"
        "pgmajfault 17\n";
    const auto vm = parse_proc_vmstat(valid_vm, 321);
    KX_ASSERT_TRUE(vm.pswpin.valid());
    KX_ASSERT_EQ(vm.pswpin.value, 42ULL);
    KX_ASSERT_EQ(vm.pswpout.value, 84ULL);
    KX_ASSERT_EQ(vm.pgfault.value, 500000ULL);
    KX_ASSERT_EQ(vm.pgmajfault.value, 17ULL);

    const auto bad_vm = parse_proc_vmstat("pswpin bad\npswpout -1\n");
    KX_ASSERT_FALSE(bad_vm.pswpin.valid());
    KX_ASSERT_EQ(bad_vm.pswpin.status, StatusCode::parse_error);
    KX_ASSERT_EQ(bad_vm.pswpout.status, StatusCode::parse_error);
}

KX_TEST_MAIN()
