#include "kernex/core/capability.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(capability_state_to_string_covers_all_states) {
    KX_ASSERT_EQ(to_string(CapabilityState::supported), "supported");
    KX_ASSERT_EQ(to_string(CapabilityState::unsupported), "unsupported");
    KX_ASSERT_EQ(to_string(CapabilityState::unavailable), "unavailable");
    KX_ASSERT_EQ(to_string(CapabilityState::permission_denied), "permission_denied");
    KX_ASSERT_EQ(to_string(CapabilityState::disabled), "disabled");
}

KX_TEST_MAIN()
