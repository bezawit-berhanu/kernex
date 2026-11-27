#pragma once

#include <string_view>

namespace kernex::core {

struct BuildMetadata {
    std::string_view version;
    std::string_view git_commit;
    std::string_view build_type;
    std::string_view target_os;
    std::string_view target_arch;
    std::string_view compiler;
    std::string_view srs_baseline;
    std::string_view protocol_version;
};

[[nodiscard]] BuildMetadata get_build_metadata() noexcept;

}  // namespace kernex::core
