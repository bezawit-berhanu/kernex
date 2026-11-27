#include "kernex/monitor/diagnosis.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::monitor;

KX_TEST(diagnosis_engine_produces_valid_json_for_normal_state) {
    MonitoringConfig cfg;
    cfg.sustained_window_samples = 1;
    DiagnosisEngine engine(cfg);

    TelemetrySnapshot snap;
    snap.monotonic_ns = 1'000'000'000ULL;
    snap.sampling_interval_ms = 2000;
    snap.valid = true;
    snap.memory.total_bytes = MetricValue<std::uint64_t>::make_ok(1000, "test", 1'000'000'000ULL);
    snap.memory.available_bytes = MetricValue<std::uint64_t>::make_ok(800, "test", 1'000'000'000ULL);
    snap.memory.utilization_percent = MetricValue<double>::make_ok(20.0, "test", 1'000'000'000ULL);

    const auto report = engine.diagnose({snap}, 1'500'000'000ULL);
    KX_ASSERT_EQ(report.classification.state, PressureState::normal);
    const std::string json = report.to_json();
    KX_ASSERT_TRUE(json.find("\"pressure_state\":\"normal\"") != std::string::npos);
}

KX_TEST_MAIN()
