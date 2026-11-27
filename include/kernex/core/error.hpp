#pragma once

#include <string>
#include <string_view>

namespace kernex::core {

enum class StatusCode {
    ok = 0,
    unsupported,
    unavailable,
    permission_denied,
    invalid_argument,
    stale_data,
    parse_error,
    io_error,
    not_found,
    already_exists,
    internal_error
};

[[nodiscard]] constexpr std::string_view to_string(StatusCode code) noexcept {
    switch (code) {
        case StatusCode::ok:
            return "ok";
        case StatusCode::unsupported:
            return "unsupported";
        case StatusCode::unavailable:
            return "unavailable";
        case StatusCode::permission_denied:
            return "permission_denied";
        case StatusCode::invalid_argument:
            return "invalid_argument";
        case StatusCode::stale_data:
            return "stale_data";
        case StatusCode::parse_error:
            return "parse_error";
        case StatusCode::io_error:
            return "io_error";
        case StatusCode::not_found:
            return "not_found";
        case StatusCode::already_exists:
            return "already_exists";
        case StatusCode::internal_error:
            return "internal_error";
    }
    return "internal_error";
}

[[nodiscard]] constexpr bool is_ok(StatusCode code) noexcept {
    return code == StatusCode::ok;
}

[[nodiscard]] constexpr bool is_unavailable_like(StatusCode code) noexcept {
    return code == StatusCode::unsupported || code == StatusCode::unavailable ||
           code == StatusCode::permission_denied || code == StatusCode::stale_data;
}

struct ErrorInfo {
    StatusCode code{StatusCode::internal_error};
    std::string message;
    std::string source;

    [[nodiscard]] std::string format() const;
};

}  // namespace kernex::core
