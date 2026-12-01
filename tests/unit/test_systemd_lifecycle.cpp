#include "kernex/platform/systemd_service.hpp"
#include "test_framework.hpp"

#include <filesystem>
#include <fstream>
#include <vector>

using namespace kernex::core;
using namespace kernex::platform;

namespace {

class FakeCommandRunner final : public ISystemCommandRunner {
public:
    int next_exit_code{0};
    std::string fail_on_substring;
    std::vector<std::string> commands;

    SystemCommandResult run(std::string_view command) override {
        commands.emplace_back(command);
        SystemCommandResult res;
        if (!fail_on_substring.empty() && command.find(fail_on_substring) != std::string_view::npos) {
            res.exit_code = 1;
            res.stderr_str = "simulated failure";
            return res;
        }
        res.exit_code = next_exit_code;
        if (command.find("is-active") != std::string_view::npos && next_exit_code == 0) {
            res.stdout_str = "active\n";
        }
        return res;
    }
};

}  // namespace

KX_TEST(systemd_preflight_rejects_unsupported_unprivileged_missing_bin_and_bad_config) {
    FakeCommandRunner runner;
    InstallOptions opts;
    MonitoringConfig cfg;

    // 1. Unsupported service manager
    opts.systemd_available = false;
    SystemdServiceManager m1(runner, opts);
    KX_ASSERT_EQ(m1.preflight_install(cfg).status(), StatusCode::unsupported);

    // 2. Invalid config
    opts.systemd_available = true;
    cfg.sampling_interval_ms = 10;
    SystemdServiceManager m2(runner, opts);
    KX_ASSERT_EQ(m2.preflight_install(cfg).status(), StatusCode::invalid_argument);
    cfg = MonitoringConfig{};

    // 3. Insufficient privilege
    opts.is_privileged = false;
    SystemdServiceManager m3(runner, opts);
    KX_ASSERT_EQ(m3.preflight_install(cfg).status(), StatusCode::permission_denied);

    // 4. Missing binary
    opts.is_privileged = true;
    opts.binary_path = "nonexistent_kernexd_bin";
    SystemdServiceManager m4(runner, opts);
    KX_ASSERT_EQ(m4.preflight_install(cfg).status(), StatusCode::not_found);
}

KX_TEST(systemd_install_partial_rollback_and_clean_uninstall) {
    const std::string base = "tmp_systemd_test";
    std::filesystem::remove_all(base);
    std::filesystem::create_directories(base + "/bin");
    const std::string bin_path = base + "/bin/kernexd";
    {
        std::ofstream f(bin_path);
        f << "dummy";
    }
    const std::string unrelated = base + "/etc/unrelated.conf";
    std::filesystem::create_directories(base + "/etc");
    {
        std::ofstream f(unrelated);
        f << "keep_me";
    }

    InstallOptions opts;
    opts.systemd_unit_dir = base + "/systemd";
    opts.config_dir = base + "/etc";
    opts.state_dir = base + "/var";
    opts.binary_path = bin_path;
    opts.systemd_available = true;
    opts.is_privileged = true;
    opts.confirm = true;

    MonitoringConfig cfg;

    // Partial install rollback when daemon-reload fails
    FakeCommandRunner fail_runner;
    fail_runner.fail_on_substring = "daemon-reload";
    SystemdServiceManager fail_mgr(fail_runner, opts);
    KX_ASSERT_FALSE(fail_mgr.install(cfg).has_value());
    KX_ASSERT_FALSE(std::filesystem::exists(opts.systemd_unit_dir + "/kernexd.service"));
    KX_ASSERT_FALSE(std::filesystem::exists(opts.config_dir + "/kernex.json"));

    // Clean install, lifecycle, and uninstall
    FakeCommandRunner ok_runner;
    SystemdServiceManager mgr(ok_runner, opts);
    KX_ASSERT_TRUE(mgr.install(cfg).has_value());
    KX_ASSERT_TRUE(std::filesystem::exists(opts.systemd_unit_dir + "/kernexd.service"));
    KX_ASSERT_TRUE(mgr.start().has_value());
    KX_ASSERT_EQ(mgr.status().state, ServiceState::running);
    KX_ASSERT_TRUE(mgr.restart().has_value());
    KX_ASSERT_TRUE(mgr.stop().has_value());
    KX_ASSERT_TRUE(mgr.uninstall().has_value());

    // KERNEX files removed, unrelated file untouched
    KX_ASSERT_FALSE(std::filesystem::exists(opts.systemd_unit_dir + "/kernexd.service"));
    KX_ASSERT_FALSE(std::filesystem::exists(opts.config_dir + "/kernex.json"));
    KX_ASSERT_TRUE(std::filesystem::exists(unrelated));

    std::filesystem::remove_all(base);
}

KX_TEST_MAIN()
