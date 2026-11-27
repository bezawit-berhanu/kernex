#include "kernex/platform/adapter.hpp"

#include "kernex/platform/linux_adapter.hpp"
#include "kernex/platform/windows_adapter.hpp"

namespace kernex::platform {

std::unique_ptr<IPlatformAdapter> create_host_platform_adapter() {
#if defined(_WIN32)
    return std::make_unique<WindowsPlatformAdapter>();
#else
    return std::make_unique<LinuxPlatformAdapter>("/proc");
#endif
}

}  // namespace kernex::platform
