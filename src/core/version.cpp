#include "kernex/core/version.hpp"

namespace kernex::core {

#ifndef KERNEX_VERSION_STRING
#define KERNEX_VERSION_STRING "0.2.0-dev"
#endif

#ifndef KERNEX_GIT_COMMIT
#define KERNEX_GIT_COMMIT "unknown"
#endif

#ifndef KERNEX_BUILD_TYPE
#define KERNEX_BUILD_TYPE "Debug"
#endif

BuildMetadata get_build_metadata() noexcept {
    BuildMetadata meta;
    meta.version = KERNEX_VERSION_STRING;
    meta.git_commit = KERNEX_GIT_COMMIT;
    meta.build_type = KERNEX_BUILD_TYPE;

#if defined(__linux__)
    meta.target_os = "linux";
#elif defined(_WIN32)
    meta.target_os = "windows";
#else
    meta.target_os = "unknown";
#endif

#if defined(__x86_64__) || defined(_M_X64)
    meta.target_arch = "x86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
    meta.target_arch = "arm64";
#else
    meta.target_arch = "unknown";
#endif

#if defined(__clang__)
    meta.compiler = "clang";
#elif defined(__GNUC__)
    meta.compiler = "gcc";
#elif defined(_MSC_VER)
    meta.compiler = "msvc";
#else
    meta.compiler = "unknown";
#endif

    meta.srs_baseline = "1.0";
    meta.protocol_version = "0.1-draft";
    return meta;
}

}  // namespace kernex::core
