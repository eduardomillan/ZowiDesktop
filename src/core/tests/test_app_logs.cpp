#include <zowi/app_logs.h>
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

struct TempDir {
    std::filesystem::path dir;
    explicit TempDir(const char *name) {
        dir = std::filesystem::temp_directory_path() / (std::string("zowi_applogs_test_") + name);
        std::filesystem::remove_all(dir);
        std::filesystem::create_directories(dir);
    }
    ~TempDir() { std::filesystem::remove_all(dir); }
    std::string file(const std::string &name) const { return (dir / name).string(); }
    void write(const std::string &name, const std::string &text) const {
        std::ofstream f(file(name), std::ios::binary);
        f << text;
    }
};

} // namespace

void test_format_and_timestamp() {
    std::cout << "test_format_and_timestamp: " << std::flush;
    const std::string ts = "2026-12-08 06:43:01.123";
    assert(zowi::formatLogLine(ts, "WARN", "bt", "no adapter") == "[2026-12-08 06:43:01.123] WARN (bt) no adapter");
    assert(zowi::formatLogLine(ts, "INFO", "", "started") == "[2026-12-08 06:43:01.123] INFO started");
    assert(zowi::timestampOf(zowi::formatLogLine(ts, "INFO", "", "started")) == ts);
    assert(zowi::timestampOf("  continuation line").empty());
    assert(zowi::timestampOf("[2026-12-08 06:43:01.12] too short").empty());
    assert(zowi::timestampOf("[2026/12/08 06:43:01.123] wrong separators").empty());

    // The current time has the GUI's shape: 23 characters, and the day is its first 10.
    const std::string now = zowi::localTimestamp();
    assert(now.size() == 23);
    assert(zowi::timestampOf("[" + now + "] x") == now);
    assert(zowi::localDay() == now.substr(0, 10));
    assert(zowi::isValidDay(zowi::localDay()));
    std::cout << "OK" << std::endl;
}

void test_severity() {
    std::cout << "test_severity: " << std::flush;
    const std::string ts = "[2026-12-08 06:43:01.123] ";
    assert(zowi::severityOfLine(ts + "DEBUG (x) a") == 0);
    assert(zowi::severityOfLine(ts + "INFO a") == 1);
    assert(zowi::severityOfLine(ts + "WARN (x) a") == 2);
    assert(zowi::severityOfLine(ts + "ERROR a") == 3);
    assert(zowi::severityOfLine(ts + "FATAL a") == 3);
    assert(zowi::severityOfLine(ts + "PLAIN a") == -1);
    assert(zowi::severityOfLine("no timestamp ERROR") == -1);

    assert(zowi::severityFromLogLevel("debug") == 0);
    assert(zowi::severityFromLogLevel("Info") == 1);
    assert(zowi::severityFromLogLevel("warn") == 2);
    assert(zowi::severityFromLogLevel("warning") == 2);
    assert(zowi::severityFromLogLevel("error") == 3);
    assert(zowi::severityFromLogLevel("nonsense") == 1);
    assert(zowi::severityFromLogLevel("") == 1);
    std::cout << "OK" << std::endl;
}

void test_file_names_and_day_check() {
    std::cout << "test_file_names_and_day_check: " << std::flush;
    assert(zowi::logFileName("cli", "2026-12-08") == "ZowiCLI-2026-12-08.log");
    assert(zowi::logFileName("gui", "2026-12-08") == "ZowiDesktop-2026-12-08.log");
    assert(zowi::logFileName("other", "2026-12-08").empty());

    assert(zowi::isValidDay("2026-12-08"));
    assert(!zowi::isValidDay("2026-12-8"));
    assert(!zowi::isValidDay("2026/12/08"));
    assert(!zowi::isValidDay("yesterday!"));
    assert(!zowi::isValidDay(""));

    const std::string dir = zowi::logDirectory();
    assert(dir.size() > 12 && dir.compare(dir.size() - 12, 12, "/ZowiDesktop") == 0);
#ifndef _WIN32
    // The folder follows XDG_DATA_HOME on Linux, as the GUI's data location does.
    setenv("XDG_DATA_HOME", "/tmp/zowi_xdg_check", 1);
    assert(zowi::logDirectory() == "/tmp/zowi_xdg_check/ZowiDesktop");
    unsetenv("XDG_DATA_HOME");
#endif
    std::cout << "OK" << std::endl;
}

void test_read_and_tail() {
    std::cout << "test_read_and_tail: " << std::flush;
    TempDir tmp("read");
    assert(zowi::readLogLines(tmp.file("missing.log")).empty());   // no file: empty, no error

    tmp.write("a.log", "[2026-12-08 06:00:00.000] INFO one\r\n\n[2026-12-08 06:00:01.000] INFO two\n"
                       "[2026-12-08 06:00:02.000] INFO three\n");
    const auto lines = zowi::readLogLines(tmp.file("a.log"));
    assert(lines.size() == 3);                          // blank line dropped, CR removed
    assert(lines[0] == "[2026-12-08 06:00:00.000] INFO one");

    const auto last = zowi::lastLines(lines, 2);
    assert(last.size() == 2 && last[0] == lines[1] && last[1] == lines[2]);
    assert(zowi::lastLines(lines, 50).size() == 3);
    assert(zowi::lastLines({}, 5).empty());
    std::cout << "OK" << std::endl;
}

void test_errors_keep_continuation_lines() {
    std::cout << "test_errors_keep_continuation_lines: " << std::flush;
    const std::vector<std::string> lines = {
        "stray line before any entry",
        "[2026-12-08 06:00:00.000] INFO quiet",
        "[2026-12-08 06:00:01.000] ERROR broke",
        "    detail of the error",
        "[2026-12-08 06:00:02.000] WARN careful",
        "[2026-12-08 06:00:03.000] DEBUG noise",
    };
    const auto out = zowi::onlyWarningsAndErrors(lines);
    assert(out.size() == 3);
    assert(out[0] == "[2026-12-08 06:00:01.000] ERROR broke");
    assert(out[1] == "    detail of the error");
    assert(out[2] == "[2026-12-08 06:00:02.000] WARN careful");
    std::cout << "OK" << std::endl;
}

void test_merge_by_timestamp() {
    std::cout << "test_merge_by_timestamp: " << std::flush;
    const std::vector<std::string> cli = {
        "[2026-12-08 06:00:00.000] INFO cli start",
        "[2026-12-08 06:00:05.000] ERROR cli fails",
        "    cli detail",
    };
    const std::vector<std::string> gui = {
        "[2026-12-08 06:00:00.000] INFO gui start",
        "[2026-12-08 06:00:03.000] INFO gui middle",
        "[2026-12-08 06:00:09.000] INFO gui end",
    };
    const auto merged = zowi::mergeByTimestamp(cli, gui);
    assert(merged.size() == 6);
    assert(merged[0] == "[2026-12-08 06:00:00.000] INFO cli start");   // same time: first source first
    assert(merged[1] == "[2026-12-08 06:00:00.000] INFO gui start");
    assert(merged[2] == "[2026-12-08 06:00:03.000] INFO gui middle");
    assert(merged[3] == "[2026-12-08 06:00:05.000] ERROR cli fails");
    assert(merged[4] == "    cli detail");                            // stays with its entry
    assert(merged[5] == "[2026-12-08 06:00:09.000] INFO gui end");

    // Tagged: the tag goes at the end of each entry's first line, and the lines still parse.
    const auto tagged = zowi::mergeByTimestamp(cli, gui, "[cli]", "[gui]");
    assert(tagged.size() == 6);
    assert(tagged[0] == "[2026-12-08 06:00:00.000] INFO cli start [cli]");
    assert(tagged[1] == "[2026-12-08 06:00:00.000] INFO gui start [gui]");
    assert(tagged[3] == "[2026-12-08 06:00:05.000] ERROR cli fails [cli]");
    assert(tagged[4] == "    cli detail");
    assert(zowi::severityOfLine(tagged[3]) == 3);
    assert(zowi::timestampOf(tagged[3]) == "2026-12-08 06:00:05.000");

    assert(zowi::mergeByTimestamp(cli, {}) == cli);
    assert(zowi::mergeByTimestamp({}, gui) == gui);
    assert(zowi::mergeByTimestamp({}, {}).empty());
    std::cout << "OK" << std::endl;
}

void test_day_number_and_prune() {
    long a = 0, b = 0;
    assert(zowi::dayNumber("1970-01-01", a) && a == 0);
    assert(zowi::dayNumber("2026-12-24", a) && zowi::dayNumber("2026-11-24", b) && a - b == 30);
    assert(zowi::dayNumber("2024-03-01", a) && zowi::dayNumber("2024-02-28", b) && a - b == 2);  // leap year
    assert(!zowi::dayNumber("2026-13-01", a));
    assert(!zowi::dayNumber("not-a-day!", a));

    TempDir tmp("prune");
    for (const char *name : {"ZowiDesktop-2026-12-24.log", "ZowiDesktop-2026-11-25.log", "ZowiDesktop-2026-11-24.log",
                             "ZowiCLI-2026-01-01.log", "ZowiCLI-2026-12-20.log", "other-2020-01-01.log",
                             "ZowiDesktop-2020-01-01.txt", "ZowiDesktop-notes.log"}) {
        std::ofstream(tmp.file(name)) << "x\n";
    }
    assert(zowi::pruneOldLogs(tmp.dir.string(), "2026-12-24", 0) == 0);
    assert(zowi::pruneOldLogs(tmp.dir.string(), "2026-12-24", 30) == 2);
    namespace fs = std::filesystem;
    assert(fs::exists(tmp.file("ZowiDesktop-2026-12-24.log")));
    assert(fs::exists(tmp.file("ZowiDesktop-2026-11-25.log")));  // 29 days old: kept
    assert(!fs::exists(tmp.file("ZowiDesktop-2026-11-24.log"))); // 30 days old: deleted
    assert(!fs::exists(tmp.file("ZowiCLI-2026-01-01.log")));
    assert(fs::exists(tmp.file("ZowiCLI-2026-12-20.log")));
    assert(fs::exists(tmp.file("other-2020-01-01.log")));
    assert(fs::exists(tmp.file("ZowiDesktop-2020-01-01.txt")));
    assert(fs::exists(tmp.file("ZowiDesktop-notes.log")));
    assert(zowi::pruneOldLogs((tmp.dir / "missing").string(), "2026-12-24", 30) == 0);

    assert(zowi::keepDaysFromConfig("30") == 30);
    assert(zowi::keepDaysFromConfig("0") == 0);
    assert(zowi::keepDaysFromConfig("") == 30);
    assert(zowi::keepDaysFromConfig("-5") == 30);
    assert(zowi::keepDaysFromConfig("abc", 7) == 7);
    std::cout << "  day number and prune ok" << std::endl;
}

int main() {
    test_format_and_timestamp();
    test_severity();
    test_file_names_and_day_check();
    test_read_and_tail();
    test_errors_keep_continuation_lines();
    test_merge_by_timestamp();
    test_day_number_and_prune();

    std::cout << "\nAll app logs tests passed!" << std::endl;
    return 0;
}
