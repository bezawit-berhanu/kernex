#pragma once

#include "kernex/core/config.hpp"
#include "kernex/core/result.hpp"
#include "kernex/core/service_lifecycle.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace kernex::platform {

struct SystemCommandResult {
    int exit_code{0};
    std::string stdout_str;
    std::string stderr_str;
};

class ISystemCommandRunner {
public:
    virtual ~ISystemCommandRunner() = default;
    [[nodiscard]] virtual SystemCommandResult run(std::string_view command) = 0;
};

class PosixCommandRunner final : public ISystemCommandRunner {
public:
    [[nodiscard]] SystemCommandResult run(std::string_view command) override;
};

struct InstallOptions {
    std::string systemd_unit_dir{"/etc/systemd/system"};
    std::string config_dir{"/etc/kernex"};
    std::string state_dir{"/var/lib/kernex"};
    std::string binary_path{"/usr/local/bin/kernexd"};
    bool systemd_available{false};
    bool is_privileged{false};
    bool dry_run{false};
    bool confirm{false};
};

[[nodiscard]] std::string generate_systemd_unit(const InstallOptions& opts);

class SystemdServiceManager final : public core::IServiceLifecycle {
public:
    SystemdServiceManager(ISystemCommandRunner& runner, InstallOptions opts = {});

    [[nodiscard]] core::Result<void> preflight_install(
        const core::MonitoringConfig& cfg) const;
    [[nodiscard]] core::Result<void> install(const core::MonitoringConfig& cfg);
    [[nodiscard]] core::Result<void> uninstall();

    [[nodiscard]] core::Result<void> start() override;
    [[nodiscard]] core::Result<void> stop() override;
    [[nodiscard]] core::Result<void> restart() override;
    [[nodiscard]] core::ServiceStatus status() const override;

private:
    ISystemCommandRunner& runner_;
    InstallOptions opts_;
};

}  // namespace kernex::platform
