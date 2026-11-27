#include "kernex/core/clock.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace kernex::core {

std::string format_epoch_ms_iso8601(std::int64_t epoch_ms) {
    const auto secs = static_cast<std::time_t>(epoch_ms / 1000);
    const auto ms = static_cast<int>(epoch_ms % 1000);

    std::tm utc_tm{};
#if defined(_WIN32)
    gmtime_s(&utc_tm, &secs);
#else
    gmtime_r(&secs, &utc_tm);
#endif

    std::ostringstream oss;
    oss << std::put_time(&utc_tm, "%Y-%m-%dT%H:%M:%S") << '.' << std::setw(3)
        << std::setfill('0') << (ms < 0 ? 0 : ms) << 'Z';
    return oss.str();
}

std::uint64_t SystemClock::monotonic_now_ns() const {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
}

std::int64_t SystemClock::wall_now_epoch_ms() const {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

std::string SystemClock::wall_now_iso8601() const {
    return format_epoch_ms_iso8601(wall_now_epoch_ms());
}

std::string FakeClock::wall_now_iso8601() const {
    return format_epoch_ms_iso8601(wall_ms_);
}

}  // namespace kernex::core
