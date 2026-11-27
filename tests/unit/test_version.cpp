#include "kernex/core/version.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(build_metadata_fields_are_populated) {
    const auto meta = get_build_metadata();
    KX_ASSERT_FALSE(meta.version.empty());
    KX_ASSERT_FALSE(meta.target_os.empty());
    KX_ASSERT_FALSE(meta.target_arch.empty());
    KX_ASSERT_EQ(meta.srs_baseline, "1.0");
}

KX_TEST_MAIN()
