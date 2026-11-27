#include "kernex/core/clock.hpp"
#include "kernex/monitor/diagnosis.hpp"
#include "kernex/monitor/sampler.hpp"
#include "kernex/platform/linux_adapter.hpp"
#include "test_framework.hpp"

#include <string>

using namespace kernex::core;
using namespace kernex::monitor;
using namespace kernex::platform;

#ifndef KERNEX_SOURCE_DIR
#define KERNEX_SOURCE_DIR "."
#endif

KX_TEST(high_pressure_fixture_triggers_critical_diagnosis_with_vmstat_correlation) {
    const std::string root = std::string(KERNEX_SOURCE_DIR) + "/tests/fixtures/proc_high_pressure";
    LinuxPlatformAdapter adapter(root);
    FakeClock clock;
    MonitoringConfig cfg;
    cfg.sustained_window_samples = 2;

    MonitorSampler sampler(adapter, clock, cfg);
    (void)sampler.sample_once();
    clock.advance_ms(2000);
    (void)sampler.sample_once();

    DiagnosisEngine engine(cfg);
    const auto report =
        engine.diagnose(sampler.history().recent(cfg.sustained_window_samples),
                        clock.monotonic_now_ns());
    KX_ASSERT_EQ(report.classification.state, PressureState::critical);
    KX_ASSERT_TRUE(report.classification.psi_used);
    KX_ASSERT_TRUE(report.summary.find("Major page faults") != std::string::npos);
    KX_ASSERT_TRUE(report.disclaimer.find("does not prove a memory leak") != std::string::npos);
}

KX_TEST_MAIN()
