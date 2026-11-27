#pragma once

#include "kernex/core/clock.hpp"

#include <cstddef>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace kernex::core {

enum class LogSeverity {
    debug = 0,
    info,
    warn,
    error,
    critical
};

[[nodiscard]] constexpr std::string_view to_string(LogSeverity sev) noexcept {
    switch (sev) {
        case LogSeverity::debug:
            return "DEBUG";
        case LogSeverity::info:
            return "INFO";
        case LogSeverity::warn:
            return "WARN";
        case LogSeverity::error:
            return "ERROR";
        case LogSeverity::critical:
            return "CRITICAL";
    }
    return "INFO";
}

struct LogRecord {
    std::string timestamp_iso8601;
    LogSeverity severity{LogSeverity::info};
    std::string component;
    std::string event_id;
    std::string message;
    std::string sanitized_context;

    [[nodiscard]] std::string to_json() const;
    [[nodiscard]] std::string to_line() const;
};

[[nodiscard]] std::string sanitize_log_text(std::string_view input);

class ILogSink {
public:
    virtual ~ILogSink() = default;
    virtual void write(const LogRecord& record) = 0;
};

class RingBufferLogSink final : public ILogSink {
public:
    explicit RingBufferLogSink(std::size_t max_records = 512)
        : max_records_(max_records == 0 ? 1 : max_records) {}

    void write(const LogRecord& record) override;
    [[nodiscard]] std::vector<LogRecord> snapshot() const;
    [[nodiscard]] std::size_t size() const;
    void clear();

private:
    std::size_t max_records_;
    mutable std::mutex mutex_;
    std::deque<LogRecord> records_;
};

class StderrLogSink final : public ILogSink {
public:
    void write(const LogRecord& record) override;
};

class Logger {
public:
    explicit Logger(const IClock& clock, LogSeverity min_severity = LogSeverity::info);

    void add_sink(std::shared_ptr<ILogSink> sink);
    void set_min_severity(LogSeverity sev) noexcept { min_severity_ = sev; }
    [[nodiscard]] LogSeverity min_severity() const noexcept { return min_severity_; }

    void log(LogSeverity severity,
             std::string_view component,
             std::string_view event_id,
             std::string_view message,
             std::string_view context = {});

    void info(std::string_view component, std::string_view event_id, std::string_view message,
              std::string_view context = {}) {
        log(LogSeverity::info, component, event_id, message, context);
    }

    void warn(std::string_view component, std::string_view event_id, std::string_view message,
              std::string_view context = {}) {
        log(LogSeverity::warn, component, event_id, message, context);
    }

    void error(std::string_view component, std::string_view event_id, std::string_view message,
               std::string_view context = {}) {
        log(LogSeverity::error, component, event_id, message, context);
    }

private:
    const IClock& clock_;
    LogSeverity min_severity_;
    std::mutex mutex_;
    std::vector<std::shared_ptr<ILogSink>> sinks_;
};

}  // namespace kernex::core
