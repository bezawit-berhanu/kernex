#include "kernex/core/tier.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(tier_kind_to_string_and_local_flag) {
    KX_ASSERT_EQ(to_string(TierKind::physical_ram), "physical_ram");
    KX_ASSERT_EQ(to_string(TierKind::local_compressed), "local_compressed");
    KX_ASSERT_EQ(to_string(TierKind::local_swap), "local_swap");
    KX_ASSERT_EQ(to_string(TierKind::remote_memory), "remote_memory");

    MemoryTierInfo remote;
    remote.kind = TierKind::remote_memory;
    remote.is_local = false;
    remote.state = CapabilityState::disabled;
    KX_ASSERT_FALSE(remote.is_local);
    KX_ASSERT_EQ(remote.state, CapabilityState::disabled);
}

KX_TEST_MAIN()
