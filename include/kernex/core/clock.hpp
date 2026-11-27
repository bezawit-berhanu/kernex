#pragma once

#include <cstdint>
#include <string>

namespace kernex::core {

class IClock {
public:
    virtual ~IClock() = default;

    [[nodiscard]] virtual std::uint64_t monotonic_now_ns() const = 0;
    [[nodiscard]] virtual std::int64_t wall_now_epoch_ms() const = 0;
    [[nodiscard]] virtual std::string wall_now_iso8601() const = 0;
};

class SystemClock final : public IClock {
public:
    [[nodiscard]] std::uint64_t monotonic_now_ns() const override;
    [[nodiscard]] std::int64_t wall_now_epoch_ms() const override;
    [[nodiscard]] std::string wall_now_iso8601() const override;
};

class FakeClock final : public IClock {
public:
    explicit FakeClock(std::uint64_t mono_ns = 1'000'000'000ULL,
                       std::int64_t wall_ms = 1795770000000LL)
        : mono_ns_(mono_ns), wall_ms_(wall_ms) {}

    void advance_ms(std::uint64_t ms) noexcept {
        mono_ns_ += ms * 1'000'000ULL;
        wall_ms_ += static_cast<std::int64_t>(ms);
    }

    void set_monotonic_ns(std::uint64_t ns) noexcept { mono_ns_ = ns; }
    void set_wall_epoch_ms(std::int64_t ms) noexcept { wall_ms_ = ms; }

    [[nodiscard]] std::uint64_t monotonic_now_ns() const override { return mono_ns_; }
    [[nodiscard]] std::int64_t wall_now_epoch_ms() const override { return wall_ms_; }
    [[nodiscard]] std::string wall_now_iso8601() const override;

private:
    std::uint64_t mono_ns_;
    std::int64_t wall_ms_;
};

[[nodiscard]] std::string format_epoch_ms_iso8601(std::int64_t epoch_ms);

}  // namespace kernex::core
