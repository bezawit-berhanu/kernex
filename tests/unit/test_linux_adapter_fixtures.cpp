#include "kernex/platform/linux_adapter.hpp"
#include "test_framework.hpp"

#include <string>

using namespace kernex::core;
using namespace kernex::platform;

#ifndef KERNEX_SOURCE_DIR
#define KERNEX_SOURCE_DIR "."
#endif

KX_TEST(linux_adapter_reads_healthy_fixture_tree) {
    const std::string root = std::string(KERNEX_SOURCE_DIR) + "/tests/fixtures/proc_healthy";
    LinuxPlatformAdapter adapter(root);

    const auto caps = adapter.query_capabilities();
    KX_ASSERT_EQ(caps.os_name, "linux");
    KX_ASSERT_EQ(caps.find("proc_meminfo")->state, CapabilityState::supported);
    KX_ASSERT_EQ(caps.find("psi_memory")->state, CapabilityState::supported);
    KX_ASSERT_EQ(caps.find("proc_stat_cpu")->state, CapabilityState::supported);
    KX_ASSERT_EQ(caps.find("proc_diskstats")->state, CapabilityState::supported);

    const auto mem = adapter.read_system_memory();
    KX_ASSERT_TRUE(mem.total_bytes.valid());
    KX_ASSERT_NEAR(mem.utilization_percent.value, 50.0, 1e-6);

    const auto psi = adapter.read_psi_memory();
    KX_ASSERT_EQ(psi.availability, StatusCode::ok);
    KX_ASSERT_NEAR(psi.some_avg10.value, 1.25, 1e-6);

    const auto vm = adapter.read_vmstat_metrics();
    KX_ASSERT_TRUE(vm.pswpin.valid());
    KX_ASSERT_EQ(vm.pswpin.value, 12ULL);
    KX_ASSERT_EQ(vm.pgmajfault.value, 123ULL);

    const auto procs = adapter.read_process_memory(5);
    KX_ASSERT_EQ(procs.size(), 2U);
    KX_ASSERT_EQ(procs[0].name, "clangd");
    KX_ASSERT_EQ(procs[1].name, "postgres");

    const auto tiers = adapter.discover_tiers();
    KX_ASSERT_EQ(tiers.size(), 4U);
    KX_ASSERT_EQ(tiers[0].state, CapabilityState::supported);
    KX_ASSERT_EQ(tiers[2].state, CapabilityState::supported);
    KX_ASSERT_EQ(tiers[3].state, CapabilityState::disabled);
    KX_ASSERT_FALSE(tiers[3].is_local);
}

KX_TEST(linux_adapter_reports_missing_psi_and_no_swap_truthfully) {
    const std::string root = std::string(KERNEX_SOURCE_DIR) + "/tests/fixtures/proc_no_psi";
    LinuxPlatformAdapter adapter(root);

    const auto caps = adapter.query_capabilities();
    KX_ASSERT_EQ(caps.find("psi_memory")->state, CapabilityState::unsupported);

    const auto psi = adapter.read_psi_memory();
    KX_ASSERT_EQ(psi.availability, StatusCode::unsupported);

    const auto tiers = adapter.discover_tiers();
    KX_ASSERT_EQ(tiers.size(), 4U);
    KX_ASSERT_EQ(tiers[2].state, CapabilityState::unavailable);
}

KX_TEST_MAIN()
