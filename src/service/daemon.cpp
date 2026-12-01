#include "kernex/core/clock.hpp"
#include "kernex/core/config.hpp"
#include "kernex/core/logging.hpp"
#include "kernex/core/version.hpp"
#include "kernex/monitor/diagnosis.hpp"
#include "kernex/monitor/sampler.hpp"
#include "kernex/platform/adapter.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

namespace {

std::atomic<bool> g_stop_requested{false};

void handle_signal(int /*sig*/) {
    g_stop_requested.store(true, std::memory_order_relaxed);
}

}  // namespace

int main(int argc, char* argv[]) {
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    bool once = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg(argv[i]);
        if (arg == "--once") {
            once = true;
        } else if (arg == "--version") {
            const auto meta = kernex::core::get_build_metadata();
            std::cout << "kernexd " << meta.version << " (" << meta.target_os << "/"
                      << meta.target_arch << ")\n";
            return 0;
        }
    }

    const kernex::core::SystemClock clock;
    auto sink = std::make_shared<kernex::core::StderrLogSink>();
    kernex::core::Logger logger(clock, kernex::core::LogSeverity::info);
    logger.add_sink(sink);

    const kernex::core::MonitoringConfig config;
    const auto cfg_valid = config.validate();
    if (!cfg_valid) {
        std::cerr << "Unsafe startup configuration: " << cfg_valid.error().format() << '\n';
        return 2;
    }

    const auto adapter = kernex::platform::create_host_platform_adapter();
    kernex::monitor::MonitorSampler sampler(*adapter, clock, config, &logger);
    kernex::monitor::DiagnosisEngine engine(config);

    logger.info("daemon", "KX-SVC-001", "kernexd service skeleton started",
                "adapter=" + std::string(adapter->adapter_name()));

    do {
        (void)sampler.sample_once(5);
        const auto diag = engine.diagnose(
            sampler.history().recent(config.sustained_window_samples), clock.monotonic_now_ns());
        logger.info("daemon", "KX-SVC-002", "Evaluated host pressure state",
                    "state=" + std::string(kernex::monitor::to_string(diag.classification.state)));
        if (once) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(config.sampling_interval_ms));
    } while (!g_stop_requested.load(std::memory_order_relaxed));

    logger.info("daemon", "KX-SVC-003", "kernexd service skeleton shutting down safely");
    return 0;
}
