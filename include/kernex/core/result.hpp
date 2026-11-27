#pragma once

#include "kernex/core/error.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

namespace kernex::core {

template <typename T>
class Result {
public:
    static Result ok(T value) {
        Result r;
        r.value_ = std::move(value);
        r.error_.code = StatusCode::ok;
        return r;
    }

    static Result err(StatusCode code, std::string message, std::string source = {}) {
        Result r;
        r.error_ = ErrorInfo{code, std::move(message), std::move(source)};
        return r;
    }

    [[nodiscard]] bool has_value() const noexcept { return value_.has_value(); }
    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }

    [[nodiscard]] const T& value() const& { return *value_; }
    [[nodiscard]] T& value() & { return *value_; }
    [[nodiscard]] T&& value() && { return std::move(*value_); }

    [[nodiscard]] const ErrorInfo& error() const noexcept { return error_; }
    [[nodiscard]] StatusCode status() const noexcept { return error_.code; }

private:
    std::optional<T> value_;
    ErrorInfo error_;
};

template <>
class Result<void> {
public:
    static Result ok() {
        Result r;
        r.error_.code = StatusCode::ok;
        return r;
    }

    static Result err(StatusCode code, std::string message, std::string source = {}) {
        Result r;
        r.error_ = ErrorInfo{code, std::move(message), std::move(source)};
        return r;
    }

    [[nodiscard]] bool has_value() const noexcept { return error_.code == StatusCode::ok; }
    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }
    [[nodiscard]] const ErrorInfo& error() const noexcept { return error_; }
    [[nodiscard]] StatusCode status() const noexcept { return error_.code; }

private:
    ErrorInfo error_;
};

template <typename T>
struct MetricValue {
    T value{};
    StatusCode status{StatusCode::unavailable};
    std::string source;
    std::uint64_t monotonic_ns{0};

    [[nodiscard]] bool valid() const noexcept { return status == StatusCode::ok; }

    static MetricValue<T> make_ok(T val, std::string src, std::uint64_t mono_ns = 0) {
        return MetricValue<T>{std::move(val), StatusCode::ok, std::move(src), mono_ns};
    }

    static MetricValue<T> make_unavailable(StatusCode code, std::string src) {
        return MetricValue<T>{T{}, code, std::move(src), 0};
    }
};

}  // namespace kernex::core
