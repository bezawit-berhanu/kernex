#include "kernex/core/capability.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(capability_lookup_and_json) {
    CapabilityReport report;
    report.os_name = "linux";
    report.arch = "x86_64";
    report.kernel_version = "6.8.0";
    report.service_manager = "systemd";
    report.capabilities.push_back(
        PlatformCapability{"psi_memory", CapabilityState::unsupported, "CONFIG_PSI=n", "linux"});
    report.capabilities.push_back(
        PlatformCapability{"proc_meminfo", CapabilityState::supported, "/proc/meminfo", "linux"});

    const auto psi = report.find("psi_memory");
    KX_ASSERT_TRUE(psi.has_value());
    KX_ASSERT_EQ(psi->state, CapabilityState::unsupported);

    KX_ASSERT_FALSE(report.find("nonexistent").has_value());

    const std::string json = report.to_json();
    KX_ASSERT_TRUE(json.find("\"os\":\"linux\"") != std::string::npos);
    KX_ASSERT_TRUE(json.find("\"state\":\"unsupported\"") != std::string::npos);
    KX_ASSERT_TRUE(json.find("\"state\":\"supported\"") != std::string::npos);
}

KX_TEST_MAIN()
