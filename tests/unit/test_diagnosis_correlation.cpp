#include "kernex/monitor/diagnosis.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::monitor;

KX_TEST(diagnosis_correlates_iowait_and_major_faults) {
    MonitoringConfig cfg;
    cfg.sustained_window_samples = 1;
    DiagnosisEngine engine(cfg);

    TelemetrySnapshot snap;
    snap.monotonic_ns = 1'000'000'000ULL;
    snap.sampling_interval_ms = 2000;
    snap.valid = true;
    snap.memory.total_bytes = MetricValue<std::uint64_t>::make_ok(1000, "test", 1'000'000'000ULL);
    snap.memory.available_bytes = MetricValue<std::uint64_t>::make_ok(50, "test", 1'000'000'000ULL);
    snap.memory.utilization_percent = MetricValue<double>::make_ok(95.0, "test", 1'000'000'000ULL);
    snap.psi.availability = StatusCode::ok;
    snap.psi.some_avg10 = MetricValue<double>::make_ok(35.0, "psi", 1'000'000'000ULL);
    snap.psi.full_avg10 = MetricValue<double>::make_ok(20.0, "psi", 1'000'000'000ULL);
    snap.vmstat.pgmajfault = MetricValue<std::uint64_t>::make_ok(500, "vmstat", 1'000'000'000ULL);

    const auto report = engine.diagnose({snap}, 1'500'000'000ULL);
    KX_ASSERT_EQ(report.classification.state, PressureState::critical);
    KX_ASSERT_TRUE(report.summary.find("Major page faults") != std::string::npos);
}

KX_TEST_MAIN()
