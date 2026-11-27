#include "kernex/platform/windows_adapter.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::platform;

KX_TEST(windows_adapter_explicitly_marks_linux_only_features_unsupported) {
    WindowsPlatformAdapter adapter;
    const auto caps = adapter.query_capabilities();
    KX_ASSERT_EQ(caps.os_name, "windows");
    KX_ASSERT_EQ(caps.find("psi_memory")->state, CapabilityState::unsupported);
    KX_ASSERT_EQ(caps.find("remote_memory")->state, CapabilityState::disabled);

    const auto psi = adapter.read_psi_memory();
    KX_ASSERT_EQ(psi.availability, StatusCode::unsupported);

    const auto vm = adapter.read_vmstat_metrics();
    KX_ASSERT_EQ(vm.pswpin.status, StatusCode::unsupported);
}

KX_TEST_MAIN()
