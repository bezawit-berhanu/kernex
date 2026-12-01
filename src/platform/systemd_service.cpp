#include "kernex/platform/systemd_service.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

#if !defined(_WIN32)
#include <sys/stat.h>
#endif

namespace kernex::platform {

SystemCommandResult PosixCommandRunner::run(std::string_view command) {
    SystemCommandResult res;
#if defined(_WIN32)
    (void)command;
    res.exit_code = 127;
    res.stderr_str = "systemd commands are unsupported on Windows";
    return res;
#else
    const std::string cmd(command);
    FILE* pipe = ::popen(cmd.c_str(), "r");
    if (pipe == nullptr) {
        res.exit_code = 127;
        res.stderr_str = "popen failed";
        return res;
    }
    char buf[256];
    while (std::fgets(buf, sizeof(buf), pipe) != nullptr) {
        res.stdout_str += buf;
    }
    res.exit_code = ::pclose(pipe);
    return res;
#endif
}

std::string generate_systemd_unit(const InstallOptions& opts) {
    std::ostringstream oss;
    oss << "[Unit]\n"
        << "Description=KERNEX Kernel-aware Networked Memory Extension Service\n"
        << "After=network-online.target\n\n"
        << "[Service]\n"
        << "Type=simple\n"
        << "ExecStart=" << opts.binary_path << "\n"
        << "Restart=on-failure\n"
        << "RestartSec=5\n"
        << "NoNewPrivileges=yes\n"
        << "PrivateTmp=yes\n"
        << "ProtectSystem=strict\n"
        << "ProtectHome=yes\n"
        << "ReadWritePaths=" << opts.state_dir << " " << opts.config_dir << "\n\n"
        << "[Install]\n"
        << "WantedBy=multi-user.target\n";
    return oss.str();
}

SystemdServiceManager::SystemdServiceManager(ISystemCommandRunner& runner, InstallOptions opts)
    : runner_(runner), opts_(std::move(opts)) {}

core::Result<void> SystemdServiceManager::preflight_install(
    const core::MonitoringConfig& cfg) const {
    if (!opts_.systemd_available) {
        return core::Result<void>::err(
            core::StatusCode::unsupported,
            "Unsupported service manager: systemd is not available on this host", "systemd");
    }
    auto cfg_res = cfg.validate();
    if (!cfg_res) {
        return cfg_res;
    }
    if (!opts_.dry_run && !opts_.is_privileged) {
        return core::Result<void>::err(
            core::StatusCode::permission_denied,
            "Insufficient privilege: root/sudo required to install systemd service", "systemd");
    }
    if (!opts_.dry_run) {
        std::error_code ec;
        if (!std::filesystem::exists(opts_.binary_path, ec)) {
            return core::Result<void>::err(
                core::StatusCode::not_found,
                "Missing dependency: kernexd binary not found at " + opts_.binary_path,
                "systemd");
        }
    }
    return core::Result<void>::ok();
}

core::Result<void> SystemdServiceManager::install(const core::MonitoringConfig& cfg) {
    auto pre = preflight_install(cfg);
    if (!pre) {
        return pre;
    }
    if (!opts_.confirm) {
        return core::Result<void>::err(
            core::StatusCode::permission_denied,
            "Installation requires explicit confirmation (--yes)", "systemd");
    }
    if (opts_.dry_run) {
        return core::Result<void>::ok();
    }

    const std::string unit_path = opts_.systemd_unit_dir + "/kernexd.service";
    const std::string conf_path = opts_.config_dir + "/kernex.json";
    std::vector<std::string> created_files;

    auto rollback_partial = [&]() {
        std::error_code ec;
        for (const auto& f : created_files) {
            std::filesystem::remove(f, ec);
        }
    };

    std::error_code ec;
    std::filesystem::create_directories(opts_.systemd_unit_dir, ec);
    std::filesystem::create_directories(opts_.config_dir, ec);
    std::filesystem::create_directories(opts_.state_dir, ec);

    {
        std::ofstream conf_out(conf_path, std::ios::out | std::ios::trunc);
        if (!conf_out.is_open()) {
            rollback_partial();
            return core::Result<void>::err(core::StatusCode::io_error,
                                           "failed to write " + conf_path, "systemd");
        }
        conf_out << cfg.to_json() << '\n';
        created_files.push_back(conf_path);
    }

    {
        std::ofstream unit_out(unit_path, std::ios::out | std::ios::trunc);
        if (!unit_out.is_open()) {
            rollback_partial();
            return core::Result<void>::err(core::StatusCode::io_error,
                                           "failed to write " + unit_path, "systemd");
        }
        unit_out << generate_systemd_unit(opts_);
        created_files.push_back(unit_path);
    }

#if !defined(_WIN32)
    ::chmod(conf_path.c_str(), S_IRUSR | S_IWUSR);
    ::chmod(unit_path.c_str(), S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
#endif

    const auto reload_res = runner_.run("systemctl daemon-reload");
    if (reload_res.exit_code != 0) {
        rollback_partial();
        return core::Result<void>::err(core::StatusCode::io_error,
                                       "systemctl daemon-reload failed; rolled back partial install",
                                       "systemd");
    }

    const auto enable_res = runner_.run("systemctl enable kernexd.service");
    if (enable_res.exit_code != 0) {
        rollback_partial();
        (void)runner_.run("systemctl daemon-reload");
        return core::Result<void>::err(core::StatusCode::io_error,
                                       "systemctl enable failed; rolled back partial install",
                                       "systemd");
    }

    return core::Result<void>::ok();
}

core::Result<void> SystemdServiceManager::uninstall() {
    if (!opts_.systemd_available) {
        return core::Result<void>::err(
            core::StatusCode::unsupported,
            "Unsupported service manager: systemd is not available on this host", "systemd");
    }
    if (!opts_.dry_run && !opts_.is_privileged) {
        return core::Result<void>::err(
            core::StatusCode::permission_denied,
            "Insufficient privilege: root/sudo required to uninstall systemd service", "systemd");
    }
    if (opts_.dry_run) {
        return core::Result<void>::ok();
    }

    (void)runner_.run("systemctl stop kernexd.service");
    (void)runner_.run("systemctl disable kernexd.service");

    std::error_code ec;
    // Only remove KERNEX-managed files
    std::filesystem::remove(opts_.systemd_unit_dir + "/kernexd.service", ec);
    std::filesystem::remove(opts_.config_dir + "/kernex.json", ec);

    const auto reload_res = runner_.run("systemctl daemon-reload");
    if (reload_res.exit_code != 0) {
        return core::Result<void>::err(core::StatusCode::io_error,
                                       "systemctl daemon-reload failed during uninstall",
                                       "systemd");
    }
    return core::Result<void>::ok();
}

core::Result<void> SystemdServiceManager::start() {
    if (!opts_.systemd_available) {
        return core::Result<void>::err(core::StatusCode::unsupported,
                                       "systemd is not available", "systemd");
    }
    if (!opts_.is_privileged) {
        return core::Result<void>::err(core::StatusCode::permission_denied,
                                       "root/sudo required to start service", "systemd");
    }
    const auto res = runner_.run("systemctl start kernexd.service");
    if (res.exit_code != 0) {
        return core::Result<void>::err(core::StatusCode::io_error,
                                       "systemctl start kernexd.service failed", "systemd");
    }
    return core::Result<void>::ok();
}

core::Result<void> SystemdServiceManager::stop() {
    if (!opts_.systemd_available) {
        return core::Result<void>::err(core::StatusCode::unsupported,
                                       "systemd is not available", "systemd");
    }
    if (!opts_.is_privileged) {
        return core::Result<void>::err(core::StatusCode::permission_denied,
                                       "root/sudo required to stop service", "systemd");
    }
    const auto res = runner_.run("systemctl stop kernexd.service");
    if (res.exit_code != 0) {
        return core::Result<void>::err(core::StatusCode::io_error,
                                       "systemctl stop kernexd.service failed", "systemd");
    }
    return core::Result<void>::ok();
}

core::Result<void> SystemdServiceManager::restart() {
    if (!opts_.systemd_available) {
        return core::Result<void>::err(core::StatusCode::unsupported,
                                       "systemd is not available", "systemd");
    }
    if (!opts_.is_privileged) {
        return core::Result<void>::err(core::StatusCode::permission_denied,
                                       "root/sudo required to restart service", "systemd");
    }
    const auto res = runner_.run("systemctl restart kernexd.service");
    if (res.exit_code != 0) {
        return core::Result<void>::err(core::StatusCode::io_error,
                                       "systemctl restart kernexd.service failed", "systemd");
    }
    return core::Result<void>::ok();
}

core::ServiceStatus SystemdServiceManager::status() const {
    core::ServiceStatus st;
    if (!opts_.systemd_available) {
        st.state = core::ServiceState::unsupported;
        st.health_summary = "systemd not available";
        return st;
    }
    const auto res = runner_.run("systemctl is-active kernexd.service");
    if (res.exit_code == 0 && res.stdout_str.find("active") != std::string::npos) {
        st.state = core::ServiceState::running;
        st.health_summary = "active (systemd)";
    } else {
        st.state = core::ServiceState::stopped;
        st.health_summary = "inactive (systemd)";
    }
    return st;
}

}  // namespace kernex::platform
