# Coding Standards

1. **C++20 Standard**: Compile with `-std=c++20` and `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror`.
2. **Error Handling**: Use `kernex::core::Result<T>` and `MetricValue<T>`. Never return `0` as a fallback for `unavailable`, `unsupported`, or `permission_denied`.
3. **Platform Isolation**: Never include `<unistd.h>`, `<sys/utsname.h>`, or `<windows.h>` in `include/kernex/core/` or `include/kernex/monitor/`.
4. **Formatting**: Follow `.clang-format` (4-space indent, 100-column limit, left-aligned pointers).
5. **Security**: Never log credentials, tokens, or raw page payloads. Use `sanitize_log_text()` on untrusted or contextual strings.
