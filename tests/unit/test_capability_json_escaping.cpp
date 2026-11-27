#include "kernex/core/capability.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(capability_report_to_json_escapes_special_chars) {
    CapabilityReport rep;
    rep.os_name = "linux";
    rep.capabilities.push_back(
        PlatformCapability{"cap\"1", CapabilityState::supported, "line\n2", "linux"});
    const std::string json = rep.to_json();
    KX_ASSERT_TRUE(json.find("cap\\\"1") != std::string::npos);
    KX_ASSERT_TRUE(json.find("line\\n2") != std::string::npos);
}

KX_TEST_MAIN()
