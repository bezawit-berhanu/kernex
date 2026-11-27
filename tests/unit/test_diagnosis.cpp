#include "kernex/monitor/diagnosis.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::monitor;

KX_TEST(diagnosis_never_claims_high_usage_proves_memory_leak) {
    MonitoringConfig cfg;
    cfg.sustained_window_samples = 1;
    DiagnosisEngine engine(cfg);

    TelemetrySnapshot snap;
    snap.monotonic_ns = 1'000'000'000ULL;
    snap.sampling_interval_ms = 2000;
    snap.valid = true;
    snap.memory.total_bytes = MetricValue<std::uint64_t>::make_ok(1000, "test", 1'000'000'000ULL);
    snap.memory.available_bytes = MetricValue<std::uint64_t>::make_ok(100, "test", 1'000'000'000ULL);
    snap.memory.utilization_percent = MetricValue<double>::make_ok(90.0, "test", 1'000'000'000ULL);

    const auto report = engine.diagnose({snap}, 1'500'000'000ULL);
    KX_ASSERT_EQ(report.classification.state, PressureState::high);
    KX_ASSERT_TRUE(report.disclaimer.find("does not prove a memory leak") != std::string::npos);
    KX_ASSERT_FALSE(report.classification.rule_id.empty());
    KX_ASSERT_FALSE(report.recommendation.empty());
}

KX_TEST_MAIN()
