#include "kernex/cli/formatter.hpp"
#include "test_framework.hpp"

using namespace kernex::cli;
using namespace kernex::core;
using namespace kernex::monitor;

KX_TEST(format_bytes_human_scales_units) {
    KX_ASSERT_EQ(format_bytes_human(512), "512 B");
    KX_ASSERT_EQ(format_bytes_human(2048), "2.00 KiB");
    KX_ASSERT_EQ(format_bytes_human(4ULL << 30), "4.00 GiB");
}

KX_TEST(format_status_text_and_json_labels_unavailable_metrics) {
    TelemetrySnapshot snap;
    snap.wall_timestamp_iso8601 = "2026-11-27T12:00:00.000Z";
    snap.source = "test-adapter";
    snap.psi.availability = StatusCode::unsupported;

    CapabilityReport caps;
    caps.os_name = "linux";
    caps.arch = "x86_64";
    caps.kernel_version = "6.8.0";

    DiagnosisReport diag;
    diag.classification.state = PressureState::unknown;
    diag.classification.rule_id = "KX-RULE-INVALID";
    diag.summary = "Unknown";
    diag.recommendation = "Check adapter";
    diag.disclaimer = "High usage does not prove a memory leak.";

    const auto text = format_status_text(snap, caps, {}, diag, false);
    KX_ASSERT_TRUE(text.find("[unsupported]") != std::string::npos);
    KX_ASSERT_TRUE(text.find("inactive (direct adapter)") != std::string::npos);

    const auto json = format_status_json(snap, caps, {}, diag, false);
    KX_ASSERT_TRUE(json.find("\"service_active\":false") != std::string::npos);
    KX_ASSERT_TRUE(json.find("\"total_bytes\":null") != std::string::npos);
}

KX_TEST_MAIN()
