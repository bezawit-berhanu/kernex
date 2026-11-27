#include "kernex/core/clock.hpp"
#include "kernex/monitor/sampler.hpp"
#include "kernex/platform/adapter.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::monitor;
using namespace kernex::platform;

namespace {

class CountingMockAdapter final : public IPlatformAdapter {
public:
    bool return_valid{true};
    std::string_view adapter_name() const noexcept override { return "counting-mock"; }
    CapabilityReport query_capabilities() const override { return {}; }
    SystemMemoryMetrics read_system_memory() const override {
        SystemMemoryMetrics m;
        if (return_valid) {
            m.total_bytes = MetricValue<std::uint64_t>::make_ok(1000, "mock");
            m.available_bytes = MetricValue<std::uint64_t>::make_ok(500, "mock");
        }
        return m;
    }
    PsiResourceMetrics read_psi_memory() const override { return {}; }
    CpuMetrics read_cpu_metrics() const override { return {}; }
    DiskIoMetrics read_disk_io_metrics() const override { return {}; }
    VmstatMetrics read_vmstat_metrics() const override { return {}; }
    LoadAvgMetrics read_loadavg_metrics() const override { return {}; }
    std::vector<ProcessMemoryInfo> read_process_memory(std::size_t) const override { return {}; }
    std::vector<MemoryTierInfo> discover_tiers() const override { return {}; }
};

}  // namespace

KX_TEST(sampler_stats_counts_valid_and_unavailable_samples) {
    FakeClock clock;
    CountingMockAdapter adapter;
    MonitoringConfig cfg;
    MonitorSampler sampler(adapter, clock, cfg);

    (void)sampler.sample_once();
    clock.advance_ms(2000);
    adapter.return_valid = false;
    (void)sampler.sample_once();

    KX_ASSERT_EQ(sampler.stats().total_samples, 2ULL);
    KX_ASSERT_EQ(sampler.stats().valid_samples, 1ULL);
    KX_ASSERT_EQ(sampler.stats().unavailable_samples, 1ULL);
    KX_ASSERT_EQ(sampler.stats().last_sample_monotonic_ns, clock.monotonic_now_ns());
}

KX_TEST_MAIN()
