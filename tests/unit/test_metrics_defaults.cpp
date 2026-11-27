#include "kernex/core/metrics.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(default_metrics_structs_are_unavailable_never_valid_zero) {
    SystemMemoryMetrics mem;
    KX_ASSERT_FALSE(mem.total_bytes.valid());
    KX_ASSERT_FALSE(mem.available_bytes.valid());
    KX_ASSERT_FALSE(mem.utilization_percent.valid());

    PsiResourceMetrics psi;
    KX_ASSERT_EQ(psi.availability, StatusCode::unavailable);
    KX_ASSERT_FALSE(psi.some_avg10.valid());

    CpuMetrics cpu;
    KX_ASSERT_FALSE(cpu.utilization_percent.valid());

    DiskIoMetrics disk;
    KX_ASSERT_FALSE(disk.reads_completed.valid());

    VmstatMetrics vm;
    KX_ASSERT_FALSE(vm.pswpin.valid());

    LoadAvgMetrics la;
    KX_ASSERT_FALSE(la.load_1m.valid());
}

KX_TEST_MAIN()
