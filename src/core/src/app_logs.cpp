#include <zowi/app_logs.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>

namespace zowi {

namespace {

// A line starts with "[YYYY-MM-DD HH:MM:SS.mmm] " (25 characters).
constexpr std::size_t kTimestampEnd = 24; // index of the closing bracket

std::string homeDir()
{
    const char *home = std::getenv("HOME");
    return home ? home : ".";
}

std::string lowerCopy(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

// One log entry: a line with a timestamp and the continuation lines after it.
struct Entry {
    std::string timestamp;
    std::vector<std::string> lines;
};

std::vector<Entry> toEntries(const std::vector<std::string> &lines, const std::string &tag)
{
    std::vector<Entry> entries;
    for (const auto &line : lines) {
        const std::string ts = timestampOf(line);
        if (ts.empty() && !entries.empty()) {
            entries.back().lines.push_back(line);
        } else {
            entries.push_back({ts, {tag.empty() ? line : line + " " + tag}});
        }
    }
    return entries;
}

} // namespace

std::string logDirectory()
{
#ifdef _WIN32
    const char *base = std::getenv("LOCALAPPDATA");
    const std::string dir = base && *base ? std::string(base) : homeDir();
#elif __APPLE__
    const std::string dir = homeDir() + "/Library/Application Support";
#else
    const char *xdg = std::getenv("XDG_DATA_HOME");
    const std::string dir = (xdg && *xdg) ? std::string(xdg) : homeDir() + "/.local/share";
#endif
    return dir + "/ZowiDesktop";
}

std::string logFileName(const std::string &source, const std::string &day)
{
    if (source == "cli") return "ZowiCLI-" + day + ".log";
    if (source == "gui") return "ZowiDesktop-" + day + ".log";
    return std::string();
}

std::string localTimestamp()
{
    const auto now = std::chrono::system_clock::now();
    const std::time_t seconds = std::chrono::system_clock::to_time_t(now);
    const auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;

    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &seconds);
#else
    localtime_r(&seconds, &local);
#endif

    char buffer[64];   // the compiler cannot prove that the int fields fit in 23 characters
    std::snprintf(buffer, sizeof buffer, "%04d-%02d-%02d %02d:%02d:%02d.%03d",
                  local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
                  local.tm_hour, local.tm_min, local.tm_sec, static_cast<int>(millis));
    return buffer;
}

std::string localDay()
{
    return localTimestamp().substr(0, 10);
}

bool isValidDay(const std::string &day)
{
    if (day.size() != 10) return false;
    for (std::size_t i = 0; i < day.size(); ++i) {
        const bool dash = (i == 4 || i == 7);
        if (dash ? day[i] != '-' : !std::isdigit(static_cast<unsigned char>(day[i]))) return false;
    }
    return true;
}

bool dayNumber(const std::string &day, long &out)
{
    if (!isValidDay(day)) return false;
    long y = std::stol(day.substr(0, 4));
    const unsigned m = static_cast<unsigned>(std::stoi(day.substr(5, 2)));
    const unsigned d = static_cast<unsigned>(std::stoi(day.substr(8, 2)));
    if (m < 1 || m > 12 || d < 1 || d > 31) return false;
    // Howard Hinnant's days_from_civil.
    y -= m <= 2;
    const long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    out = era * 146097 + static_cast<long>(doe) - 719468;
    return true;
}

int pruneOldLogs(const std::string &dir, const std::string &today, int keepDays)
{
    long todayNumber = 0;
    if (keepDays <= 0 || !dayNumber(today, todayNumber)) return 0;
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::directory_iterator it(dir, ec), end;
    if (ec) return 0;
    int removed = 0;
    for (; it != end; it.increment(ec)) {
        if (ec) break;
        const std::string name = it->path().filename().string();
        std::string day;
        for (const char *prefix : {"ZowiDesktop-", "ZowiCLI-"}) {
            const std::string p(prefix);
            if (name.size() == p.size() + 14 && name.compare(0, p.size(), p) == 0
                && name.compare(name.size() - 4, 4, ".log") == 0)
                day = name.substr(p.size(), 10);
        }
        long n = 0;
        if (day.empty() || !dayNumber(day, n) || todayNumber - n < keepDays) continue;
        std::error_code rmEc;
        if (it->is_regular_file(rmEc) && fs::remove(it->path(), rmEc)) ++removed;
    }
    return removed;
}

int keepDaysFromConfig(const std::string &value, int fallback)
{
    if (value.empty() || value.size() > 6) return fallback;
    for (const char c : value)
        if (!std::isdigit(static_cast<unsigned char>(c))) return fallback;
    return std::stoi(value);
}

std::string formatLogLine(const std::string &timestamp, const std::string &level,
                          const std::string &category, const std::string &message)
{
    std::string line = "[" + timestamp + "] " + level;
    if (!category.empty()) line += " (" + category + ")";
    line += " " + message;
    return line;
}

int severityFromLogLevel(const std::string &name)
{
    const std::string v = lowerCopy(name);
    if (v == "debug") return 0;
    if (v == "warning" || v == "warn") return 2;
    if (v == "error") return 3;
    return 1;
}

std::string timestampOf(const std::string &line)
{
    if (line.size() <= kTimestampEnd || line[0] != '[' || line[kTimestampEnd] != ']') return std::string();
    const std::string ts = line.substr(1, kTimestampEnd - 1);
    // YYYY-MM-DD HH:MM:SS.mmm
    static const std::string shape = "dddd-dd-dd dd:dd:dd.ddd";
    for (std::size_t i = 0; i < ts.size(); ++i) {
        const char want = shape[i];
        const bool ok = want == 'd' ? std::isdigit(static_cast<unsigned char>(ts[i])) != 0 : ts[i] == want;
        if (!ok) return std::string();
    }
    return ts;
}

int severityOfLine(const std::string &line)
{
    if (timestampOf(line).empty()) return -1;
    std::size_t pos = kTimestampEnd + 1;
    while (pos < line.size() && line[pos] == ' ') ++pos;
    std::string word;
    while (pos < line.size() && std::isalpha(static_cast<unsigned char>(line[pos]))) word += line[pos++];
    if (word == "DEBUG") return 0;
    if (word == "INFO") return 1;
    if (word == "WARN") return 2;
    if (word == "ERROR" || word == "FATAL") return 3;
    return -1;
}

std::vector<std::string> readLogLines(const std::string &path)
{
    std::vector<std::string> lines;
    std::ifstream file(path);
    if (!file.is_open()) return lines;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) lines.push_back(line);
    }
    return lines;
}

std::vector<std::string> lastLines(const std::vector<std::string> &lines, std::size_t count)
{
    const std::size_t start = lines.size() > count ? lines.size() - count : 0;
    return std::vector<std::string>(lines.begin() + static_cast<std::ptrdiff_t>(start), lines.end());
}

std::vector<std::string> onlyWarningsAndErrors(const std::vector<std::string> &lines)
{
    std::vector<std::string> out;
    bool keep = false;
    for (const auto &line : lines) {
        if (!timestampOf(line).empty()) keep = severityOfLine(line) >= 2;
        if (keep) out.push_back(line);
    }
    return out;
}

std::vector<std::string> mergeByTimestamp(const std::vector<std::string> &first,
                                          const std::vector<std::string> &second,
                                          const std::string &firstTag,
                                          const std::string &secondTag)
{
    const auto a = toEntries(first, firstTag);
    const auto b = toEntries(second, secondTag);
    std::vector<std::string> out;
    std::size_t i = 0, j = 0;
    while (i < a.size() || j < b.size()) {
        const bool takeFirst = j >= b.size() || (i < a.size() && a[i].timestamp <= b[j].timestamp);
        const Entry &entry = takeFirst ? a[i++] : b[j++];
        out.insert(out.end(), entry.lines.begin(), entry.lines.end());
    }
    return out;
}

} // namespace zowi
