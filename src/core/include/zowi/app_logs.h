#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Daily log files of the GUI and the CLI (see docs/project/PRIVACY.md and
// docs/project/ZOWI_CLI_HOWTO.md, "Logs"). Qt-free: the GUI writes the same
// format from its own message handler, the CLI from its own, and `zowi_cli logs`
// reads both with these functions.
//
// Line format (the GUI's):  [2026-12-08 06:43:01.123] LEVEL (category) message
// The "(category)" part is left out when the category is empty.
namespace zowi {

// Folder of the daily logs: the GUI's <GenericDataLocation>/ZowiDesktop, that is
// $XDG_DATA_HOME or ~/.local/share/ZowiDesktop on Linux, ~/Library/Application
// Support/ZowiDesktop on macOS, %LOCALAPPDATA%\ZowiDesktop on Windows.
std::string logDirectory();

// File name of one day's log: source "cli" gives ZowiCLI-YYYY-MM-DD.log, source
// "gui" gives ZowiDesktop-YYYY-MM-DD.log. `day` is YYYY-MM-DD.
std::string logFileName(const std::string &source, const std::string &day);

// Local date (YYYY-MM-DD) and local time with milliseconds (YYYY-MM-DD HH:MM:SS.mmm).
std::string localDay();
std::string localTimestamp();

// True for a string of the form YYYY-MM-DD (digits only; the calendar is not checked).
bool isValidDay(const std::string &day);

// Days from 1970-01-01 to a YYYY-MM-DD day (proleptic Gregorian calendar), or
// false when the text is not a valid day.
bool dayNumber(const std::string &day, long &out);

// Deletes the daily logs (ZowiDesktop-YYYY-MM-DD.log and ZowiCLI-YYYY-MM-DD.log,
// nothing else) of `dir` that are `keepDays` days old or older than `today`: with
// keepDays 30, today and the 29 days before it stay. keepDays <= 0 deletes nothing.
// Returns how many files were deleted.
int pruneOldLogs(const std::string &dir, const std::string &today, int keepDays);

// The config `log_keep_days` value as a number of days: a whole number, 0 or more
// (0 = keep every file). Anything else gives `fallback`.
int keepDaysFromConfig(const std::string &value, int fallback = 30);

// Builds one line in the format above.
std::string formatLogLine(const std::string &timestamp, const std::string &level,
                          const std::string &category, const std::string &message);

// Minimum severity from a config log_level value: 0 debug, 1 info, 2 warning, 3 error.
// Unknown values mean info, as in the GUI.
int severityFromLogLevel(const std::string &name);

// Severity of a log line by its level word: DEBUG 0, INFO 1, WARN 2, ERROR and
// FATAL 3. -1 when the line has no known level (for example a continuation line).
int severityOfLine(const std::string &line);

// The timestamp inside the brackets of a line ("YYYY-MM-DD HH:MM:SS.mmm"), or
// empty when the line does not start with one.
std::string timestampOf(const std::string &line);

// Lines of a file without the line breaks; empty when the file does not exist.
std::vector<std::string> readLogLines(const std::string &path);

// The last `count` lines (all of them when there are fewer).
std::vector<std::string> lastLines(const std::vector<std::string> &lines, std::size_t count);

// Only the entries of warning or error level. A line without a timestamp belongs
// to the entry before it (a message may span several lines).
std::vector<std::string> onlyWarningsAndErrors(const std::vector<std::string> &lines);

// Merges the lines of two logs (for example the CLI and the GUI of one day) in
// timestamp order. Entries with the same timestamp keep the order of `first`
// before `second`; continuation lines stay with their entry. A non-empty tag is
// added after a space at the end of the first line of each entry of that log
// (the start of the line, timestamp and level, stays as it is).
std::vector<std::string> mergeByTimestamp(const std::vector<std::string> &first,
                                          const std::vector<std::string> &second,
                                          const std::string &firstTag = std::string(),
                                          const std::string &secondTag = std::string());

} // namespace zowi
