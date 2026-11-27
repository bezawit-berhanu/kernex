#include "kernex/cli/formatter.hpp"
#include "test_framework.hpp"

using namespace kernex::cli;

KX_TEST(format_bytes_human_boundaries) {
    KX_ASSERT_EQ(format_bytes_human(0), "0 B");
    KX_ASSERT_EQ(format_bytes_human(1023), "1023 B");
    KX_ASSERT_EQ(format_bytes_human(1024), "1.00 KiB");
    KX_ASSERT_EQ(format_bytes_human(1ULL << 20), "1.00 MiB");
    KX_ASSERT_EQ(format_bytes_human(1ULL << 40), "1.00 TiB");
}

KX_TEST_MAIN()
