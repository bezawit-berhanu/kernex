#include "kernex/monitor/diagnostics_bundle.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::monitor;

KX_TEST(diagnostic_bundle_contains_health_and_sanitized_logs) {
    CapabilityReport caps;
    caps.os_name = "linux";
    caps.capabilities.push_back(
        PlatformCapability{"proc_meminfo", CapabilityState::supported, "/proc/meminfo", "linux"});

    TelemetrySnapshot snap;
    snap.valid = true;

    const auto health = evaluate_component_health(caps, snap, true);
    KX_ASSERT_EQ(health.size(), 4U);
    KX_ASSERT_EQ(health[1].status, HealthStatus::healthy);

    DiagnosticBundle bundle;
    bundle.generated_at_iso8601 = "2026-11-27T12:00:00.000Z";
    bundle.kernex_version = "0.2.0";
    bundle.capabilities = caps;
    bundle.health_checks = health;
    bundle.sanitized_logs.push_back(LogRecord{"2026-11-27T12:00:00.000Z", LogSeverity::info,
                                              "core", "KX-1", "ok", ""});

    const std::string json = bundle.to_json();
    KX_ASSERT_TRUE(json.find("\"kernex_version\":\"0.2.0\"") != std::string::npos);
    KX_ASSERT_TRUE(json.find("\"sanitized_logs\"") != std::string::npos);
}

KX_TEST_MAIN()
