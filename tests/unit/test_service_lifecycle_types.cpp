#include "kernex/core/service_lifecycle.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(service_state_to_string_covers_all_states) {
    KX_ASSERT_EQ(to_string(ServiceState::unknown), "unknown");
    KX_ASSERT_EQ(to_string(ServiceState::stopped), "stopped");
    KX_ASSERT_EQ(to_string(ServiceState::starting), "starting");
    KX_ASSERT_EQ(to_string(ServiceState::running), "running");
    KX_ASSERT_EQ(to_string(ServiceState::stopping), "stopping");
    KX_ASSERT_EQ(to_string(ServiceState::degraded), "degraded");
    KX_ASSERT_EQ(to_string(ServiceState::failed), "failed");
    KX_ASSERT_EQ(to_string(ServiceState::unsupported), "unsupported");
}

KX_TEST_MAIN()
