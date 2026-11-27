#include "kernex/core/capability.hpp"

#include <sstream>

namespace kernex::core {

namespace {

std::string json_escape(std::string_view input) {
    std::string out;
    out.reserve(input.size() + 8);
    for (const char ch : input) {
        switch (ch) {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                out += ch;
                break;
        }
    }
    return out;
}

}  // namespace

std::optional<PlatformCapability> CapabilityReport::find(std::string_view name) const {
    for (const auto& cap : capabilities) {
        if (cap.name == name) {
            return cap;
        }
    }
    return std::nullopt;
}

std::string CapabilityReport::to_json() const {
    std::ostringstream oss;
    oss << "{\"os\":\"" << json_escape(os_name) << "\",\"arch\":\"" << json_escape(arch)
        << "\",\"kernel_version\":\"" << json_escape(kernel_version)
        << "\",\"service_manager\":\"" << json_escape(service_manager)
        << "\",\"capabilities\":[";
    for (std::size_t i = 0; i < capabilities.size(); ++i) {
        const auto& c = capabilities[i];
        if (i > 0) {
            oss << ',';
        }
        oss << "{\"name\":\"" << json_escape(c.name) << "\",\"state\":\""
            << to_string(c.state) << "\",\"detail\":\"" << json_escape(c.detail)
            << "\",\"platform\":\"" << json_escape(c.platform) << "\"}";
    }
    oss << "]}";
    return oss.str();
}

}  // namespace kernex::core
