#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(meminfo_rejects_unexpected_units_and_overflow) {
    const char* bad_unit = "MemTotal: 1024 MB\nMemAvailable: 512 kB\n";
    const auto m1 = parse_proc_meminfo(bad_unit);
    KX_ASSERT_FALSE(m1.total_bytes.valid());
    KX_ASSERT_EQ(m1.total_bytes.status, StatusCode::parse_error);

    const char* overflow = "MemTotal: 18446744073709551615 kB\nMemAvailable: 100 kB\n";
    const auto m2 = parse_proc_meminfo(overflow);
    KX_ASSERT_FALSE(m2.total_bytes.valid());
    KX_ASSERT_EQ(m2.total_bytes.status, StatusCode::parse_error);
}

KX_TEST(meminfo_parses_extended_dirty_and_anon_fields) {
    const char* ext =
        "MemTotal: 10000 kB\n"
        "MemAvailable: 5000 kB\n"
        "Dirty: 128 kB\n"
        "Writeback: 16 kB\n"
        "AnonPages: 4096 kB\n"
        "Shmem: 256 kB\n";
    const auto m = parse_proc_meminfo(ext);
    KX_ASSERT_TRUE(m.dirty_bytes.valid());
    KX_ASSERT_EQ(m.dirty_bytes.value, 128ULL * 1024ULL);
    KX_ASSERT_EQ(m.writeback_bytes.value, 16ULL * 1024ULL);
    KX_ASSERT_EQ(m.anon_pages_bytes.value, 4096ULL * 1024ULL);
    KX_ASSERT_EQ(m.shmem_bytes.value, 256ULL * 1024ULL);
}

KX_TEST_MAIN()
