#include "kernex/monitor/pressure_classifier.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::monitor;

namespace {

TelemetrySnapshot make_snap(std::uint64_t mono_ns,
                            double util_pct,
                            bool with_psi,
                            double some10 = 0.0,
                            double full10 = 0.0) {
    TelemetrySnapshot s;
    s.monotonic_ns = mono_ns;
    s.sampling_interval_ms = 2000;
    s.valid = true;
    s.memory.total_bytes = MetricValue<std::uint64_t>::make_ok(1000, "test", mono_ns);
    s.memory.available_bytes = MetricValue<std::uint64_t>::make_ok(500, "test", mono_ns);
    s.memory.utilization_percent = MetricValue<double>::make_ok(util_pct, "test", mono_ns);
    if (with_psi) {
        s.psi.availability = StatusCode::ok;
        s.psi.some_avg10 = MetricValue<double>::make_ok(some10, "psi", mono_ns);
        s.psi.full_avg10 = MetricValue<double>::make_ok(full10, "psi", mono_ns);
    } else {
        s.psi.availability = StatusCode::unsupported;
    }
    return s;
}

}  // namespace

KX_TEST(classifier_ignores_transient_spike_and_requires_sustained_evidence) {
    MonitoringConfig cfg;
    cfg.sustained_window_samples = 3;
    PressureClassifier clf(cfg);

    std::vector<TelemetrySnapshot> window = {
        make_snap(1'000'000'000ULL, 50.0, true, 1.0, 0.0),
        make_snap(3'000'000'000ULL, 55.0, true, 2.0, 0.0),
        make_snap(5'000'000'000ULL, 85.0, true, 25.0, 0.0),
    };
    const auto res = clf.classify(window, 5'500'000'000ULL);
    KX_ASSERT_EQ(res.state, PressureState::normal);
}

KX_TEST(classifier_detects_sustained_high_psi_and_stale_metrics) {
    MonitoringConfig cfg;
    cfg.sustained_window_samples = 2;
    cfg.stale_threshold_ms = 5000;
    PressureClassifier clf(cfg);

    std::vector<TelemetrySnapshot> window = {
        make_snap(1'000'000'000ULL, 85.0, true, 22.0, 1.0),
        make_snap(3'000'000'000ULL, 86.0, true, 24.0, 2.0),
    };
    const auto high_res = clf.classify(window, 4'000'000'000ULL);
    KX_ASSERT_EQ(high_res.state, PressureState::high);
    KX_ASSERT_TRUE(high_res.psi_used);
    KX_ASSERT_EQ(high_res.rule_id, "KX-RULE-PSI-HIGH");

    const auto stale_res = clf.classify(window, 20'000'000'000ULL);
    KX_ASSERT_EQ(stale_res.state, PressureState::unknown);
    KX_ASSERT_TRUE(stale_res.stale);
    KX_ASSERT_EQ(stale_res.rule_id, "KX-RULE-STALE");
}

KX_TEST(classifier_falls_back_to_utilization_when_psi_missing) {
    MonitoringConfig cfg;
    cfg.sustained_window_samples = 2;
    PressureClassifier clf(cfg);

    std::vector<TelemetrySnapshot> window = {
        make_snap(1'000'000'000ULL, 80.0, false),
        make_snap(3'000'000'000ULL, 82.0, false),
    };
    const auto res = clf.classify(window, 3'500'000'000ULL);
    KX_ASSERT_EQ(res.state, PressureState::elevated);
    KX_ASSERT_FALSE(res.psi_used);
    KX_ASSERT_EQ(res.rule_id, "KX-RULE-UTIL-ELEVATED");
}

KX_TEST(classifier_handles_empty_invalid_and_critical_boundaries) {
    MonitoringConfig cfg;
    cfg.sustained_window_samples = 2;
    PressureClassifier clf(cfg);

    const auto empty_res = clf.classify({}, 1'000'000'000ULL);
    KX_ASSERT_EQ(empty_res.state, PressureState::unknown);
    KX_ASSERT_EQ(empty_res.rule_id, "KX-RULE-EMPTY");

    TelemetrySnapshot invalid_snap;
    invalid_snap.valid = false;
    const auto inv_res = clf.classify({invalid_snap}, 1'000'000'000ULL);
    KX_ASSERT_EQ(inv_res.state, PressureState::unknown);
    KX_ASSERT_EQ(inv_res.rule_id, "KX-RULE-INVALID");

    std::vector<TelemetrySnapshot> crit_window = {
        make_snap(1'000'000'000ULL, 96.0, true, 30.0, 16.0),
        make_snap(3'000'000'000ULL, 97.0, true, 35.0, 20.0),
    };
    const auto crit_res = clf.classify(crit_window, 3'500'000'000ULL);
    KX_ASSERT_EQ(crit_res.state, PressureState::critical);
    KX_ASSERT_EQ(crit_res.rule_id, "KX-RULE-PSI-CRITICAL");
}

KX_TEST_MAIN()
