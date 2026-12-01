#include "kernex/platform/linux_proc_parser.hpp"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>

namespace kernex::platform {

namespace {

std::string_view trim(std::string_view s) {
    while (!s.empty() &&
           (s.front() == ' ' || s.front() == '\t' || s.front() == '\r' || s.front() == '\n')) {
        s.remove_prefix(1);
    }
    while (!s.empty() &&
           (s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n')) {
        s.remove_suffix(1);
    }
    return s;
}

bool parse_u64(std::string_view s, std::uint64_t& out) {
    s = trim(s);
    if (s.empty() || s.front() == '-') {
        return false;
    }
    const char* begin = s.data();
    const char* end = s.data() + s.size();
    auto [ptr, ec] = std::from_chars(begin, end, out);
    return ec == std::errc{} && ptr == end;
}

bool parse_double(std::string_view s, double& out) {
    s = trim(s);
    if (s.empty()) {
        return false;
    }
    std::string tmp(s);
    char* end_ptr = nullptr;
    const double val = std::strtod(tmp.c_str(), &end_ptr);
    if (end_ptr == tmp.c_str() || *end_ptr != '\0' || !std::isfinite(val)) {
        return false;
    }
    out = val;
    return true;
}

bool parse_meminfo_kb_value(std::string_view rest, std::uint64_t& bytes_out) {
    rest = trim(rest);
    if (rest.empty()) {
        return false;
    }
    const std::size_t sp = rest.find_first_of(" \t");
    const std::string_view num_part = (sp == std::string_view::npos) ? rest : rest.substr(0, sp);
    std::uint64_t kb = 0;
    if (!parse_u64(num_part, kb)) {
        return false;
    }
    if (sp != std::string_view::npos) {
        const std::string_view unit = trim(rest.substr(sp));
        if (!unit.empty() && unit != "kB" && unit != "KB") {
            return false;
        }
    }
    if (kb > std::numeric_limits<std::uint64_t>::max() / 1024ULL) {
        return false;
    }
    bytes_out = kb * 1024ULL;
    return true;
}

bool parse_psi_line(std::string_view line,
                    double& avg10,
                    double& avg60,
                    double& avg300,
                    std::uint64_t& total_us) {
    bool has_10 = false;
    bool has_60 = false;
    bool has_300 = false;
    bool has_total = false;

    std::size_t pos = 0;
    while (pos < line.size()) {
        while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t')) {
            ++pos;
        }
        if (pos >= line.size()) {
            break;
        }
        const std::size_t next = line.find_first_of(" \t", pos);
        const std::string_view token =
            (next == std::string_view::npos) ? line.substr(pos) : line.substr(pos, next - pos);
        pos = (next == std::string_view::npos) ? line.size() : next;

        const std::size_t eq = token.find('=');
        if (eq == std::string_view::npos) {
            continue;
        }
        const std::string_view key = token.substr(0, eq);
        const std::string_view val = token.substr(eq + 1);

        if (key == "avg10") {
            if (!parse_double(val, avg10) || avg10 < 0.0 || avg10 > 100.0) {
                return false;
            }
            has_10 = true;
        } else if (key == "avg60") {
            if (!parse_double(val, avg60) || avg60 < 0.0 || avg60 > 100.0) {
                return false;
            }
            has_60 = true;
        } else if (key == "avg300") {
            if (!parse_double(val, avg300) || avg300 < 0.0 || avg300 > 100.0) {
                return false;
            }
            has_300 = true;
        } else if (key == "total") {
            if (!parse_u64(val, total_us)) {
                return false;
            }
            has_total = true;
        }
    }
    return has_10 && has_60 && has_300 && has_total;
}

}  // namespace

core::SystemMemoryMetrics parse_proc_meminfo(std::string_view content,
                                             std::uint64_t monotonic_ns,
                                             std::string_view source) {
    core::SystemMemoryMetrics m;
    const std::string src(source);

    if (content.empty()) {
        return m;
    }

    bool any_malformed = false;
    std::size_t pos = 0;
    while (pos < content.size()) {
        const std::size_t nl = content.find('\n', pos);
        const std::string_view line = trim(
            (nl == std::string_view::npos) ? content.substr(pos) : content.substr(pos, nl - pos));
        pos = (nl == std::string_view::npos) ? content.size() : nl + 1;
        if (line.empty()) {
            continue;
        }

        const std::size_t colon = line.find(':');
        if (colon == std::string_view::npos) {
            any_malformed = true;
            continue;
        }
        const std::string_view key = trim(line.substr(0, colon));
        const std::string_view val_str = trim(line.substr(colon + 1));

        std::uint64_t bytes = 0;
        if (key == "MemTotal") {
            if (parse_meminfo_kb_value(val_str, bytes)) {
                m.total_bytes = core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            } else {
                m.total_bytes =
                    core::MetricValue<std::uint64_t>::make_unavailable(core::StatusCode::parse_error, src);
                any_malformed = true;
            }
        } else if (key == "MemAvailable") {
            if (parse_meminfo_kb_value(val_str, bytes)) {
                m.available_bytes =
                    core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            } else {
                m.available_bytes =
                    core::MetricValue<std::uint64_t>::make_unavailable(core::StatusCode::parse_error, src);
                any_malformed = true;
            }
        } else if (key == "MemFree") {
            if (parse_meminfo_kb_value(val_str, bytes)) {
                m.free_bytes = core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            } else {
                any_malformed = true;
            }
        } else if (key == "Cached") {
            if (parse_meminfo_kb_value(val_str, bytes)) {
                m.cached_bytes = core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            }
        } else if (key == "Buffers") {
            if (parse_meminfo_kb_value(val_str, bytes)) {
                m.buffers_bytes = core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            }
        } else if (key == "Dirty") {
            if (parse_meminfo_kb_value(val_str, bytes)) {
                m.dirty_bytes = core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            }
        } else if (key == "Writeback") {
            if (parse_meminfo_kb_value(val_str, bytes)) {
                m.writeback_bytes =
                    core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            }
        } else if (key == "AnonPages") {
            if (parse_meminfo_kb_value(val_str, bytes)) {
                m.anon_pages_bytes =
                    core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            }
        } else if (key == "Shmem") {
            if (parse_meminfo_kb_value(val_str, bytes)) {
                m.shmem_bytes = core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            }
        } else if (key == "SwapTotal") {
            if (parse_meminfo_kb_value(val_str, bytes)) {
                m.swap_total_bytes =
                    core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            }
        } else if (key == "SwapFree") {
            if (parse_meminfo_kb_value(val_str, bytes)) {
                m.swap_free_bytes =
                    core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            }
        }
    }

    if (m.total_bytes.valid() && m.total_bytes.value > 0 && m.available_bytes.valid()) {
        const std::uint64_t total = m.total_bytes.value;
        const std::uint64_t avail =
            (m.available_bytes.value <= total) ? m.available_bytes.value : total;
        const std::uint64_t used = total - avail;
        const double pct = (static_cast<double>(used) / static_cast<double>(total)) * 100.0;
        m.used_bytes = core::MetricValue<std::uint64_t>::make_ok(used, src, monotonic_ns);
        m.utilization_percent = core::MetricValue<double>::make_ok(pct, src, monotonic_ns);
    } else if (any_malformed) {
        if (!m.total_bytes.valid()) {
            m.total_bytes = core::MetricValue<std::uint64_t>::make_unavailable(
                core::StatusCode::parse_error, src);
        }
        m.used_bytes = core::MetricValue<std::uint64_t>::make_unavailable(
            core::StatusCode::parse_error, src);
        m.utilization_percent =
            core::MetricValue<double>::make_unavailable(core::StatusCode::parse_error, src);
    }

    return m;
}

core::PsiResourceMetrics parse_proc_psi_memory(std::string_view content,
                                               std::uint64_t monotonic_ns,
                                               std::string_view source) {
    core::PsiResourceMetrics psi;
    psi.source = std::string(source);

    if (content.empty()) {
        psi.availability = core::StatusCode::unavailable;
        return psi;
    }

    bool saw_some = false;
    bool saw_full = false;
    bool malformed = false;

    std::size_t pos = 0;
    while (pos < content.size()) {
        const std::size_t nl = content.find('\n', pos);
        const std::string_view line = trim(
            (nl == std::string_view::npos) ? content.substr(pos) : content.substr(pos, nl - pos));
        pos = (nl == std::string_view::npos) ? content.size() : nl + 1;
        if (line.empty()) {
            continue;
        }

        double a10 = 0.0;
        double a60 = 0.0;
        double a300 = 0.0;
        std::uint64_t total_us = 0;

        if (line.rfind("some ", 0) == 0) {
            if (parse_psi_line(line.substr(5), a10, a60, a300, total_us)) {
                psi.some_avg10 = core::MetricValue<double>::make_ok(a10, psi.source, monotonic_ns);
                psi.some_avg60 = core::MetricValue<double>::make_ok(a60, psi.source, monotonic_ns);
                psi.some_avg300 =
                    core::MetricValue<double>::make_ok(a300, psi.source, monotonic_ns);
                psi.some_total_us =
                    core::MetricValue<std::uint64_t>::make_ok(total_us, psi.source, monotonic_ns);
                saw_some = true;
            } else {
                malformed = true;
            }
        } else if (line.rfind("full ", 0) == 0) {
            if (parse_psi_line(line.substr(5), a10, a60, a300, total_us)) {
                psi.full_avg10 = core::MetricValue<double>::make_ok(a10, psi.source, monotonic_ns);
                psi.full_avg60 = core::MetricValue<double>::make_ok(a60, psi.source, monotonic_ns);
                psi.full_avg300 =
                    core::MetricValue<double>::make_ok(a300, psi.source, monotonic_ns);
                psi.full_total_us =
                    core::MetricValue<std::uint64_t>::make_ok(total_us, psi.source, monotonic_ns);
                saw_full = true;
            } else {
                malformed = true;
            }
        } else {
            malformed = true;
        }
    }

    if (malformed || !saw_some || !saw_full) {
        psi.availability = core::StatusCode::parse_error;
    } else {
        psi.availability = core::StatusCode::ok;
    }
    return psi;
}

core::Result<RawCpuTimes> parse_proc_stat_cpu(std::string_view content, std::string_view source) {
    if (content.empty()) {
        return core::Result<RawCpuTimes>::err(core::StatusCode::unavailable,
                                              "empty /proc/stat content", std::string(source));
    }

    RawCpuTimes raw;
    bool found_agg = false;

    std::size_t pos = 0;
    while (pos < content.size()) {
        const std::size_t nl = content.find('\n', pos);
        const std::string_view line = trim(
            (nl == std::string_view::npos) ? content.substr(pos) : content.substr(pos, nl - pos));
        pos = (nl == std::string_view::npos) ? content.size() : nl + 1;
        if (line.empty()) {
            continue;
        }

        if (line.rfind("cpu ", 0) == 0) {
            std::istringstream iss{std::string(line)};
            std::string label;
            if (!(iss >> label >> raw.user >> raw.nice >> raw.system >> raw.idle)) {
                return core::Result<RawCpuTimes>::err(core::StatusCode::parse_error,
                                                      "malformed aggregate cpu line",
                                                      std::string(source));
            }
            (void)(iss >> raw.iowait >> raw.irq >> raw.softirq >> raw.steal);
            found_agg = true;
        } else if (line.rfind("cpu", 0) == 0 && line.size() > 3 &&
                   line[3] >= '0' && line[3] <= '9') {
            ++raw.core_count;
        }
    }

    if (!found_agg) {
        return core::Result<RawCpuTimes>::err(core::StatusCode::parse_error,
                                              "missing aggregate cpu line", std::string(source));
    }
    return core::Result<RawCpuTimes>::ok(raw);
}

core::CpuMetrics compute_cpu_delta(const RawCpuTimes& prev,
                                   const RawCpuTimes& curr,
                                   std::uint64_t monotonic_ns,
                                   std::string_view source) {
    core::CpuMetrics m;
    const std::string src(source);

    if (curr.core_count > 0) {
        m.core_count = core::MetricValue<std::uint32_t>::make_ok(curr.core_count, src, monotonic_ns);
    }

    const std::uint64_t prev_total = prev.total();
    const std::uint64_t curr_total = curr.total();
    if (curr_total <= prev_total) {
        return m;
    }

    const double dt = static_cast<double>(curr_total - prev_total);
    const double d_idle = static_cast<double>(curr.idle_all() >= prev.idle_all()
                                                  ? curr.idle_all() - prev.idle_all()
                                                  : 0);
    const double d_user =
        static_cast<double>((curr.user + curr.nice) >= (prev.user + prev.nice)
                                ? (curr.user + curr.nice) - (prev.user + prev.nice)
                                : 0);
    const double d_sys =
        static_cast<double>((curr.system + curr.irq + curr.softirq) >=
                                    (prev.system + prev.irq + prev.softirq)
                                ? (curr.system + curr.irq + curr.softirq) -
                                      (prev.system + prev.irq + prev.softirq)
                                : 0);
    const double d_iowait =
        static_cast<double>(curr.iowait >= prev.iowait ? curr.iowait - prev.iowait : 0);

    m.utilization_percent =
        core::MetricValue<double>::make_ok(((dt - d_idle) / dt) * 100.0, src, monotonic_ns);
    m.user_percent = core::MetricValue<double>::make_ok((d_user / dt) * 100.0, src, monotonic_ns);
    m.system_percent = core::MetricValue<double>::make_ok((d_sys / dt) * 100.0, src, monotonic_ns);
    m.iowait_percent =
        core::MetricValue<double>::make_ok((d_iowait / dt) * 100.0, src, monotonic_ns);
    return m;
}

core::DiskIoMetrics parse_proc_diskstats(std::string_view content,
                                         std::uint64_t monotonic_ns,
                                         std::string_view source) {
    core::DiskIoMetrics d;
    const std::string src(source);
    if (content.empty()) {
        return d;
    }

    std::uint64_t total_reads = 0;
    std::uint64_t total_writes = 0;
    std::uint64_t total_sec_read = 0;
    std::uint64_t total_sec_write = 0;
    std::uint64_t total_in_prog = 0;
    std::uint64_t total_io_ms = 0;
    bool parsed_any = false;

    std::size_t pos = 0;
    while (pos < content.size()) {
        const std::size_t nl = content.find('\n', pos);
        const std::string_view line = trim(
            (nl == std::string_view::npos) ? content.substr(pos) : content.substr(pos, nl - pos));
        pos = (nl == std::string_view::npos) ? content.size() : nl + 1;
        if (line.empty()) {
            continue;
        }

        std::istringstream iss{std::string(line)};
        std::uint64_t major = 0;
        std::uint64_t minor = 0;
        std::string dev_name;
        std::uint64_t reads = 0;
        std::uint64_t reads_merged = 0;
        std::uint64_t sec_read = 0;
        std::uint64_t read_ms = 0;
        std::uint64_t writes = 0;
        std::uint64_t writes_merged = 0;
        std::uint64_t sec_write = 0;
        std::uint64_t write_ms = 0;
        std::uint64_t in_prog = 0;
        std::uint64_t io_ms = 0;

        if (!(iss >> major >> minor >> dev_name >> reads >> reads_merged >> sec_read >> read_ms >>
              writes >> writes_merged >> sec_write >> write_ms >> in_prog >> io_ms)) {
            continue;
        }

        if (dev_name.rfind("loop", 0) == 0 || dev_name.rfind("ram", 0) == 0) {
            continue;
        }

        total_reads += reads;
        total_writes += writes;
        total_sec_read += sec_read;
        total_sec_write += sec_write;
        total_in_prog += in_prog;
        total_io_ms += io_ms;
        parsed_any = true;
    }

    if (parsed_any) {
        d.reads_completed =
            core::MetricValue<std::uint64_t>::make_ok(total_reads, src, monotonic_ns);
        d.writes_completed =
            core::MetricValue<std::uint64_t>::make_ok(total_writes, src, monotonic_ns);
        d.sectors_read =
            core::MetricValue<std::uint64_t>::make_ok(total_sec_read, src, monotonic_ns);
        d.sectors_written =
            core::MetricValue<std::uint64_t>::make_ok(total_sec_write, src, monotonic_ns);
        d.io_in_progress =
            core::MetricValue<std::uint64_t>::make_ok(total_in_prog, src, monotonic_ns);
        d.io_time_ms = core::MetricValue<std::uint64_t>::make_ok(total_io_ms, src, monotonic_ns);
    }
    return d;
}

core::VmstatMetrics parse_proc_vmstat(std::string_view content,
                                      std::uint64_t monotonic_ns,
                                      std::string_view source) {
    core::VmstatMetrics v;
    const std::string src(source);
    if (content.empty()) {
        return v;
    }

    std::size_t pos = 0;
    while (pos < content.size()) {
        const std::size_t nl = content.find('\n', pos);
        const std::string_view line = trim(
            (nl == std::string_view::npos) ? content.substr(pos) : content.substr(pos, nl - pos));
        pos = (nl == std::string_view::npos) ? content.size() : nl + 1;
        if (line.empty()) {
            continue;
        }

        const std::size_t sp = line.find_first_of(" \t");
        if (sp == std::string_view::npos) {
            continue;
        }
        const std::string_view key = line.substr(0, sp);
        const std::string_view val_str = trim(line.substr(sp + 1));

        std::uint64_t val = 0;
        if (key == "pswpin") {
            if (parse_u64(val_str, val)) {
                v.pswpin = core::MetricValue<std::uint64_t>::make_ok(val, src, monotonic_ns);
            } else {
                v.pswpin = core::MetricValue<std::uint64_t>::make_unavailable(
                    core::StatusCode::parse_error, src);
            }
        } else if (key == "pswpout") {
            if (parse_u64(val_str, val)) {
                v.pswpout = core::MetricValue<std::uint64_t>::make_ok(val, src, monotonic_ns);
            } else {
                v.pswpout = core::MetricValue<std::uint64_t>::make_unavailable(
                    core::StatusCode::parse_error, src);
            }
        } else if (key == "pgfault") {
            if (parse_u64(val_str, val)) {
                v.pgfault = core::MetricValue<std::uint64_t>::make_ok(val, src, monotonic_ns);
            }
        } else if (key == "pgmajfault") {
            if (parse_u64(val_str, val)) {
                v.pgmajfault = core::MetricValue<std::uint64_t>::make_ok(val, src, monotonic_ns);
            }
        }
    }
    return v;
}

core::LoadAvgMetrics parse_proc_loadavg(std::string_view content,
                                        std::uint64_t monotonic_ns,
                                        std::string_view source) {
    core::LoadAvgMetrics la;
    const std::string src(source);
    content = trim(content);
    if (content.empty()) {
        return la;
    }

    std::istringstream iss{std::string(content)};
    std::string s1;
    std::string s5;
    std::string s15;
    std::string threads;
    if (!(iss >> s1 >> s5 >> s15)) {
        la.load_1m =
            core::MetricValue<double>::make_unavailable(core::StatusCode::parse_error, src);
        return la;
    }

    double l1 = 0.0;
    double l5 = 0.0;
    double l15 = 0.0;
    if (!parse_double(s1, l1) || !parse_double(s5, l5) || !parse_double(s15, l15) || l1 < 0.0 ||
        l5 < 0.0 || l15 < 0.0) {
        la.load_1m =
            core::MetricValue<double>::make_unavailable(core::StatusCode::parse_error, src);
        return la;
    }

    la.load_1m = core::MetricValue<double>::make_ok(l1, src, monotonic_ns);
    la.load_5m = core::MetricValue<double>::make_ok(l5, src, monotonic_ns);
    la.load_15m = core::MetricValue<double>::make_ok(l15, src, monotonic_ns);

    if (iss >> threads) {
        const std::size_t slash = threads.find('/');
        if (slash != std::string::npos) {
            std::uint64_t run_t = 0;
            std::uint64_t tot_t = 0;
            if (parse_u64(std::string_view(threads).substr(0, slash), run_t) &&
                parse_u64(std::string_view(threads).substr(slash + 1), tot_t)) {
                la.runnable_threads = core::MetricValue<std::uint32_t>::make_ok(
                    static_cast<std::uint32_t>(run_t), src, monotonic_ns);
                la.total_threads = core::MetricValue<std::uint32_t>::make_ok(
                    static_cast<std::uint32_t>(tot_t), src, monotonic_ns);
            }
        }
    }
    return la;
}

core::ProcessMemoryInfo parse_proc_pid_status(std::int32_t pid,
                                              std::string_view content,
                                              std::uint64_t monotonic_ns) {
    core::ProcessMemoryInfo info;
    info.pid = pid;
    const std::string src = "/proc/" + std::to_string(pid) + "/status";

    if (content.empty()) {
        info.access_status = core::StatusCode::unavailable;
        return info;
    }

    bool found_name = false;
    std::size_t pos = 0;
    while (pos < content.size()) {
        const std::size_t nl = content.find('\n', pos);
        const std::string_view line = trim(
            (nl == std::string_view::npos) ? content.substr(pos) : content.substr(pos, nl - pos));
        pos = (nl == std::string_view::npos) ? content.size() : nl + 1;
        if (line.empty()) {
            continue;
        }

        const std::size_t colon = line.find(':');
        if (colon == std::string_view::npos) {
            continue;
        }
        const std::string_view key = trim(line.substr(0, colon));
        const std::string_view val = trim(line.substr(colon + 1));

        std::uint64_t bytes = 0;
        if (key == "Name") {
            info.name = std::string(val);
            found_name = true;
        } else if (key == "VmRSS") {
            if (parse_meminfo_kb_value(val, bytes)) {
                info.rss_bytes = core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            }
        } else if (key == "VmSize") {
            if (parse_meminfo_kb_value(val, bytes)) {
                info.vm_size_bytes =
                    core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            }
        } else if (key == "VmSwap") {
            if (parse_meminfo_kb_value(val, bytes)) {
                info.swap_bytes =
                    core::MetricValue<std::uint64_t>::make_ok(bytes, src, monotonic_ns);
            }
        }
    }

    info.access_status = found_name ? core::StatusCode::ok : core::StatusCode::parse_error;
    return info;
}

core::Result<std::vector<core::SwapDeviceInfo>> parse_proc_swaps(std::string_view content,
                                                                 std::string_view source) {
    if (content.empty()) {
        return core::Result<std::vector<core::SwapDeviceInfo>>::err(
            core::StatusCode::unavailable, "empty /proc/swaps content", std::string(source));
    }

    std::vector<core::SwapDeviceInfo> devices;
    std::size_t pos = 0;
    bool first_line = true;
    while (pos < content.size()) {
        const std::size_t nl = content.find('\n', pos);
        const std::string_view line = trim(
            (nl == std::string_view::npos) ? content.substr(pos) : content.substr(pos, nl - pos));
        pos = (nl == std::string_view::npos) ? content.size() : nl + 1;
        if (line.empty()) {
            continue;
        }
        if (first_line) {
            first_line = false;
            if (line.rfind("Filename", 0) == 0) {
                continue;
            }
        }

        std::istringstream iss{std::string(line)};
        core::SwapDeviceInfo dev;
        std::uint64_t size_kb = 0;
        std::uint64_t used_kb = 0;
        if (!(iss >> dev.device >> dev.type >> size_kb >> used_kb >> dev.priority)) {
            return core::Result<std::vector<core::SwapDeviceInfo>>::err(
                core::StatusCode::parse_error, "malformed /proc/swaps line", std::string(source));
        }
        dev.size_bytes = size_kb * 1024ULL;
        dev.used_bytes = used_kb * 1024ULL;
        devices.push_back(std::move(dev));
    }
    return core::Result<std::vector<core::SwapDeviceInfo>>::ok(std::move(devices));
}

core::Result<core::ZramDeviceInfo> parse_zram_sysfs(std::string_view name,
                                                    std::string_view disksize_str,
                                                    std::string_view comp_algo_str,
                                                    std::string_view mm_stat_str) {
    core::ZramDeviceInfo info;
    info.name = std::string(name);
    if (!parse_u64(disksize_str, info.disksize_bytes)) {
        return core::Result<core::ZramDeviceInfo>::err(core::StatusCode::parse_error,
                                                      "invalid zram disksize", info.name);
    }

    // comp_algorithm format: "lzo [lz4] zstd" -> extract bracketed active algorithm if present
    const std::string_view algo_trimmed = trim(comp_algo_str);
    const std::size_t lb = algo_trimmed.find('[');
    const std::size_t rb = algo_trimmed.find(']');
    if (lb != std::string_view::npos && rb != std::string_view::npos && rb > lb + 1) {
        info.comp_algorithm = std::string(algo_trimmed.substr(lb + 1, rb - lb - 1));
    } else {
        info.comp_algorithm = std::string(algo_trimmed);
    }

    if (!trim(mm_stat_str).empty()) {
        std::istringstream iss{std::string(mm_stat_str)};
        if (!(iss >> info.orig_data_bytes >> info.compr_data_bytes >> info.mem_used_total_bytes)) {
            return core::Result<core::ZramDeviceInfo>::err(core::StatusCode::parse_error,
                                                          "malformed zram mm_stat", info.name);
        }
        if (info.compr_data_bytes > 0) {
            info.compression_ratio = static_cast<double>(info.orig_data_bytes) /
                                     static_cast<double>(info.compr_data_bytes);
        }
    }
    return core::Result<core::ZramDeviceInfo>::ok(std::move(info));
}

core::ZswapStatus parse_zswap_params(std::string_view enabled_str,
                                     std::string_view compressor_str,
                                     std::string_view max_pool_pct_str,
                                     std::string_view zpool_str) {
    core::ZswapStatus st;
    const std::string_view en = trim(enabled_str);
    if (en.empty()) {
        st.availability = core::StatusCode::unsupported;
        return st;
    }

    st.availability = core::StatusCode::ok;
    st.enabled = (en == "Y" || en == "y" || en == "1");
    st.compressor = std::string(trim(compressor_str));
    st.zpool = std::string(trim(zpool_str));

    std::uint64_t pct = 0;
    if (parse_u64(max_pool_pct_str, pct) && pct <= 100) {
        st.max_pool_percent = static_cast<std::uint32_t>(pct);
    }
    return st;
}

}  // namespace kernex::platform
