#include "kernex/core/logging.hpp"

#include <algorithm>
#include <cctype>
#include <iostream>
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

std::string to_lower_ascii(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

}  // namespace

std::string sanitize_log_text(std::string_view input) {
    std::string out(input);
    const std::string lower = to_lower_ascii(input);
    static constexpr std::string_view kSensitiveKeys[] = {
        "password=", "passwd=", "secret=", "token=", "private_key=",
        "api_key=",  "auth=",   "credential=", "page_payload="};

    for (const auto key : kSensitiveKeys) {
        std::size_t pos = 0;
        while ((pos = lower.find(key, pos)) != std::string::npos) {
            const std::size_t val_start = pos + key.size();
            std::size_t val_end = out.find_first_of(" \t\r\n,;\"'", val_start);
            if (val_end == std::string::npos) {
                val_end = out.size();
            }
            out.replace(val_start, val_end - val_start, "[REDACTED]");
            pos = val_start + 10;
        }
    }
    return out;
}

std::string LogRecord::to_json() const {
    std::ostringstream oss;
    oss << "{\"timestamp\":\"" << json_escape(timestamp_iso8601) << "\",\"severity\":\""
        << to_string(severity) << "\",\"component\":\"" << json_escape(component)
        << "\",\"event_id\":\"" << json_escape(event_id) << "\",\"message\":\""
        << json_escape(message) << "\",\"context\":\"" << json_escape(sanitized_context) << "\"}";
    return oss.str();
}

std::string LogRecord::to_line() const {
    std::ostringstream oss;
    oss << timestamp_iso8601 << " [" << to_string(severity) << "] " << component << " ("
        << event_id << "): " << message;
    if (!sanitized_context.empty()) {
        oss << " | " << sanitized_context;
    }
    return oss.str();
}

void RingBufferLogSink::write(const LogRecord& record) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (records_.size() >= max_records_) {
        records_.pop_front();
    }
    records_.push_back(record);
}

std::vector<LogRecord> RingBufferLogSink::snapshot() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return {records_.begin(), records_.end()};
}

std::size_t RingBufferLogSink::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return records_.size();
}

void RingBufferLogSink::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    records_.clear();
}

void StderrLogSink::write(const LogRecord& record) {
    std::cerr << record.to_line() << '\n';
}

Logger::Logger(const IClock& clock, LogSeverity min_severity)
    : clock_(clock), min_severity_(min_severity) {}

void Logger::add_sink(std::shared_ptr<ILogSink> sink) {
    if (!sink) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    sinks_.push_back(std::move(sink));
}

void Logger::log(LogSeverity severity,
                 std::string_view component,
                 std::string_view event_id,
                 std::string_view message,
                 std::string_view context) {
    if (static_cast<int>(severity) < static_cast<int>(min_severity_)) {
        return;
    }

    LogRecord rec;
    rec.timestamp_iso8601 = clock_.wall_now_iso8601();
    rec.severity = severity;
    rec.component = std::string(component);
    rec.event_id = std::string(event_id);
    rec.message = sanitize_log_text(message);
    rec.sanitized_context = sanitize_log_text(context);

    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& sink : sinks_) {
        sink->write(rec);
    }
}

}  // namespace kernex::core
