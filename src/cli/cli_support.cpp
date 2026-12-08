// `zowi_cli support-bundle`: one zip file with what support needs to see a problem:
// the doctor report, the settings and where they come from, the version and the recent
// daily logs. Read only; the zip is the only file it writes.

#include "cli_commands.h"

#include <zowi/app_logs.h>
#include <zowi/config_store.h>
#include <zowi/diagnostics.h>
#include <zowi/zip_writer.h>

#include <QString>
#include <QSysInfo>

#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <regex>
#include <sstream>
#include <string>

namespace zowi_cli {

namespace {

// "YYYY-MM-DD" (local time) of a moment, and a stamp for the default file name.
std::string formatTime(std::time_t moment, const char *format)
{
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &moment);
#else
    localtime_r(&moment, &local);
#endif
    char buffer[32];
    std::strftime(buffer, sizeof buffer, format, &local);
    return buffer;
}

} // namespace

int runSupportBundle(const SupportArgs &a)
{
    const std::time_t now = std::time(nullptr);
    const std::string today = formatTime(now, "%Y-%m-%d");
    const std::string firstDay = formatTime(now - static_cast<std::time_t>(a.days - 1) * 86400, "%Y-%m-%d");
    const std::string system = QSysInfo::prettyProductName().toStdString();

    zowi::ZipWriter zip;

    std::ostringstream readme;
    readme << "Zowi Desktop support bundle\n"
           << "Made: " << zowi::localTimestamp() << "\n"
           << "zowi_cli: " << ZOWI_VERSION << "\n"
           << "System: " << system << "\n"
           << "Logs: from " << firstDay << " to " << today << "\n\n"
           << "Contents:\n"
           << "  doctor.txt, doctor.json  the checks of zowi_cli doctor\n"
           << "  config-sources.txt       each setting and the layer it comes from\n"
           << "  version.txt              the version of zowi_cli and of the system\n"
           << "  logs/                    the daily logs of zowi_cli and of the app\n\n"
           << "The logs and the doctor report can contain the Bluetooth address and the name of the\n"
           << "robot, and the messages exchanged with it. Send this file only to the support service.\n";
    zip.addFile("README.txt", readme.str());

    zip.addFile("version.txt", std::string("zowi_cli ") + ZOWI_VERSION + "\n" + system + "\n");

    const auto checks = currentDoctorChecks();
    zip.addFile("doctor.txt", zowi::diagnostics::formatText(checks));
    zip.addFile("doctor.json", zowi::diagnostics::toJson(checks) + "\n");

    zowi::ConfigStore store("src/config.json");
    store.applyOverrides();
    zip.addFile("config-sources.txt", configSourcesText(store));

    // The daily logs of the last N days: ZowiCLI-DATE.log and ZowiDesktop-DATE.log.
    const std::regex logName(R"((ZowiCLI|ZowiDesktop)-(\d{4}-\d{2}-\d{2})\.log)");
    int logFiles = 0;
    const std::string logFolder = zowi::logDirectory();
    std::error_code ec;
    if (std::filesystem::is_directory(logFolder, ec)) {   // no folder yet: no logs, not an error
        for (const auto &entry : std::filesystem::directory_iterator(
                 logFolder, std::filesystem::directory_options::skip_permission_denied, ec)) {
            const std::string file = entry.path().filename().string();
            std::smatch match;
            if (!std::regex_match(file, match, logName)) continue;
            const std::string day = match[2].str();
            if (day < firstDay || day > today) continue;
            std::ifstream in(entry.path(), std::ios::binary);
            zip.addFile("logs/" + file, std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()));
            ++logFiles;
        }
    }

    const std::string out = a.out.empty()
            ? "ZowiSupport-" + formatTime(now, "%Y-%m-%d-%H%M") + ".zip"
            : a.out;
    if (!zip.writeTo(out)) {
        std::cerr << "Could not write " << out << std::endl;
        return 1;
    }
    std::cout << "Support bundle written: " << out << " (" << zip.entryCount() << " files, "
              << logFiles << " log file(s) from " << firstDay << " to " << today << ")" << std::endl;
    return 0;
}

} // namespace zowi_cli
