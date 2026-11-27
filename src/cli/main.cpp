#include "kernex/cli/router.hpp"
#include "kernex/core/clock.hpp"
#include "kernex/core/logging.hpp"
#include "kernex/platform/adapter.hpp"

#include <iostream>
#include <memory>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    const kernex::core::SystemClock clock;
    auto log_sink = std::make_shared<kernex::core::RingBufferLogSink>(256);
    kernex::core::Logger logger(clock, kernex::core::LogSeverity::info);
    logger.add_sink(log_sink);

    const auto adapter = kernex::platform::create_host_platform_adapter();

    kernex::cli::CliContext ctx;
    ctx.out = &std::cout;
    ctx.err = &std::cerr;
    ctx.clock = &clock;
    ctx.adapter = adapter.get();
    ctx.log_sink = log_sink;
    ctx.logger = &logger;

    std::vector<std::string> args;
    args.reserve(argc > 1 ? static_cast<std::size_t>(argc - 1) : 0);
    for (int i = 1; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }

    const auto code = kernex::cli::dispatch_command(args, ctx);
    return kernex::cli::to_int(code);
}
