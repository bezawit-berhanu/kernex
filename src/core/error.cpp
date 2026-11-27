#include "kernex/core/error.hpp"

#include <sstream>

namespace kernex::core {

std::string ErrorInfo::format() const {
    std::ostringstream oss;
    oss << "[" << to_string(code) << "]";
    if (!source.empty()) {
        oss << " (" << source << ")";
    }
    if (!message.empty()) {
        oss << " " << message;
    }
    return oss.str();
}

}  // namespace kernex::core
