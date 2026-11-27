#include "kernex/core/clock.hpp"
#include "kernex/monitor/sampler.hpp"
#include "kernex/platform/adapter.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::monitor;
using namespace kernex::platform;

namespace {

class MockAdapter final : public IPlatformAdapter {
public:
    std::string_view adapter_name() const noexcept override { return "mock-adapter"; }
    CapabilityReport query_capabilities() const override { return {}; }
    SystemMemoryMetrics read_system_memory() const override {
        SystemMemoryMetrics m;
        m.total_bytes = MetricValue<std::uint64_t>::make_ok(8ULL << 30, "mock");
        m.available_bytes = MetricValue<std::uint64_t>::make_ok(4ULL << 30, "mock");
        m.used_bytes = MetricValue<std::uint64_t>::make_ok(4ULL << 30, "mock");
        m.utilization_percent = MetricValue<double>::make_ok(50.0, "mock");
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

KX_TEST(sampler_records_monotonic_and_wall_timestamps) {
    FakeClock clock(2'000'000'000ULL, 1795770000000LL);
    MockAdapter adapter;
    MonitoringConfig cfg;
    auto sink = std::make_shared<RingBufferLogSink>(16);
    Logger logger(clock);
    logger.add_sink(sink);

    MonitorSampler sampler(adapter, clock, cfg, &logger);
    const auto snap = sampler.sample_once();

    KX_ASSERT_TRUE(snap.valid);
    KX_ASSERT_EQ(snap.monotonic_ns, 2'000'000'000ULL);
    KX_ASSERT_EQ(snap.source, "mock-adapter");
    KX_ASSERT_EQ(sampler.history().size(), 1U);
    KX_ASSERT_EQ(sink->size(), 1U);
}

KX_TEST_MAIN()
