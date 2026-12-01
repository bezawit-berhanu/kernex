#include "kernex/platform/linux_adapter.hpp"
#include "kernex/platform/linux_proc_parser.hpp"
#include "test_framework.hpp"

#include <string>

using namespace kernex::core;
using namespace kernex::platform;

#ifndef KERNEX_SOURCE_DIR
#define KERNEX_SOURCE_DIR "."
#endif

KX_TEST(linux_adapter_detects_swaps_zram_and_zswap_from_fixtures) {
    const std::string proc = std::string(KERNEX_SOURCE_DIR) + "/tests/fixtures/proc_healthy";
    const std::string sys = std::string(KERNEX_SOURCE_DIR) + "/tests/fixtures/sys_healthy";
    LinuxPlatformAdapter adapter(proc, sys);

    const auto swaps = adapter.read_swap_devices();
    KX_ASSERT_TRUE(swaps.has_value());
    KX_ASSERT_EQ(swaps.value().size(), 2U);
    KX_ASSERT_EQ(swaps.value()[0].device, "/dev/nvme0n1p3");
    KX_ASSERT_EQ(swaps.value()[0].type, "partition");

    const auto zram = adapter.read_zram_devices();
    KX_ASSERT_EQ(zram.size(), 1U);
    KX_ASSERT_EQ(zram[0].name, "zram0");
    KX_ASSERT_EQ(zram[0].comp_algorithm, "lz4");
    KX_ASSERT_EQ(zram[0].disksize_bytes, 2147483648ULL);
    KX_ASSERT_NEAR(zram[0].compression_ratio, 2.5, 1e-6);

    const auto zswap = adapter.read_zswap_status();
    KX_ASSERT_EQ(zswap.availability, StatusCode::ok);
    KX_ASSERT_TRUE(zswap.enabled);
    KX_ASSERT_EQ(zswap.compressor, "zstd");
    KX_ASSERT_EQ(zswap.max_pool_percent, 20U);

    const auto tiers = adapter.discover_tiers();
    KX_ASSERT_EQ(tiers.size(), 4U);
    KX_ASSERT_EQ(tiers[1].kind, TierKind::local_compressed);
    KX_ASSERT_EQ(tiers[1].state, CapabilityState::supported);
    KX_ASSERT_EQ(tiers[3].kind, TierKind::remote_memory);
    KX_ASSERT_FALSE(tiers[3].is_local);
}

KX_TEST(parsers_handle_malformed_swaps_and_absent_zswap) {
    KX_ASSERT_EQ(parse_proc_swaps("").status(), StatusCode::unavailable);
    KX_ASSERT_EQ(parse_proc_swaps("bad line").status(), StatusCode::parse_error);
    KX_ASSERT_EQ(parse_zswap_params("", "", "", "").availability, StatusCode::unsupported);
}

KX_TEST_MAIN()
