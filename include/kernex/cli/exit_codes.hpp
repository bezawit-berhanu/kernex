#pragma once

namespace kernex::cli {

enum class ExitCode : int {
    ok = 0,
    invalid_arguments = 2,
    permission_denied = 3,
    service_unavailable = 4,
    unsupported_platform = 5,
    incompatible_peer = 6,
    internal_error = 10
};

[[nodiscard]] constexpr int to_int(ExitCode code) noexcept {
    return static_cast<int>(code);
}

}  // namespace kernex::cli
