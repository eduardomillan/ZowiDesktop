#include "cli_state.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QTemporaryFile>
#include <QString>
#include <zowi/message_parser.h>
#include <zowi/protocol.h>
#include <zowi/config_store.h>
#include <zowi/app_logs.h>
#ifdef _WIN32
#include <io.h>
#endif

namespace zowi_cli {

std::mutex g_mtx;
std::condition_variable g_cv;
std::string g_robotName;
std::string g_appId;
float g_battery = -1.0f;
bool g_connected = false;
bool g_connectedOnce = false;
bool g_dataReceived = false;
bool g_ack = false;        // software ack (&&A)
bool g_finalAck = false;   // final ack (&&F), after EEPROM write
zowi::MovementSequencer g_moveSequencer;

// Canonical identity/battery state; applyRobotMessageUnlocked mirrors its
// fields into the globals below.
static zowi::RobotState s_robotState;
std::atomic<bool> g_quit{false};
#ifdef _WIN32
int g_stdinFd = _fileno(stdin);
#else
int g_stdinFd = STDIN_FILENO;
#endif
bool g_debugLog = false;

// Daily log file ZowiCLI-YYYY-MM-DD.log: the same lines as the GUI writes, filtered by log_level.
static std::mutex s_logFileMutex;
static std::ofstream s_logFile;
static std::string s_logFileDay;
static int s_logFileSeverity = 1;   // 0 debug, 1 info, 2 warning, 3 error
static bool s_logFileWarned = false;

// Shared protocol frame reassembler (&&...%% frames + legacy lines), guarded
// by g_mtx like every other piece of global state.
static zowi::MessageParser s_parser;

// When the last data chunk from the robot arrived (for `status`). Guarded by g_mtx.
static std::chrono::steady_clock::time_point s_lastRobotDataAt;
static bool s_hasRobotData = false;

const char *const kFactoryFirmwarePath = "src/firmware/ZOWI_BASE_v2.hex";
const char *const kAlarmFirmwarePath = "src/firmware/ZOWI_Alarm_v2.hex";
const char *const kAdivinawiFirmwarePath = "src/firmware/ZOWI_Adivinawi_v2.hex";
const int kDiscoveryTimeoutMs = 6000;

void resetRobotState()
{
    loadLogLevel();
    std::lock_guard<std::mutex> lock(g_mtx);
    s_parser.reset();
    s_hasRobotData = false;
    s_robotState.clear();
    g_moveSequencer.reset();
    g_robotName.clear();
    g_appId.clear();
    g_battery = -1.0f;
    g_connected = false;
    g_connectedOnce = false;
    g_dataReceived = false;
    g_ack = false;
    g_finalAck = false;
}

// Built-in path of a bundled file (Qt resources of app.qrc and i18n.qrc).
static QString builtInPathFor(const std::string &relativePath)
{
    const QString rel = QString::fromStdString(relativePath);
    if (rel.startsWith(QStringLiteral("src/firmware/")))
        return QStringLiteral(":/firmware/") + rel.mid(13);
    return QStringLiteral(":/") + rel;  // src/config.json, i18n/<file>
}

static std::string readBuiltIn(const std::string &relativePath)
{
    QFile file(builtInPathFor(relativePath));
    if (!file.open(QIODevice::ReadOnly)) return std::string();
    return file.readAll().toStdString();
}

std::string compiledConfigSource()
{
    std::error_code ec;
    return std::filesystem::exists("src/config.json", ec) ? "folder" : "built-in";
}

zowi::ConfigStore compiledConfig()
{
    if (compiledConfigSource() == "folder") return zowi::ConfigStore("src/config.json");
    zowi::ConfigStore store;
    const std::string json = readBuiltIn("src/config.json");
    if (!json.empty()) store.loadFromString(json);
    return store;
}

zowi::ConfigStore effectiveConfig()
{
    zowi::ConfigStore store = compiledConfig();
    store.applyOverrides();
    return store;
}

bool bundledFileAvailable(const std::string &relativePath)
{
    std::error_code ec;
    return std::filesystem::exists(relativePath, ec) || QFile::exists(builtInPathFor(relativePath));
}

std::string firmwareFileFor(const std::string &requested, std::string &tempCopy)
{
    tempCopy.clear();
    std::error_code ec;
    if (std::filesystem::exists(requested, ec)) return requested;
    const bool bundled = requested == kFactoryFirmwarePath || requested == kAlarmFirmwarePath
                         || requested == kAdivinawiFirmwarePath;
    if (!bundled) return std::string();
    const std::string data = readBuiltIn(requested);
    if (data.empty()) return std::string();
    QTemporaryFile tmp(QDir::tempPath() + QStringLiteral("/zowi_cli-XXXXXX.hex"));
    tmp.setAutoRemove(false);
    if (!tmp.open()) return std::string();
    const bool written = tmp.write(data.data(), static_cast<qint64>(data.size()))
                         == static_cast<qint64>(data.size());
    tmp.close();
    tempCopy = tmp.fileName().toStdString();
    if (!written) {
        std::filesystem::remove(tempCopy, ec);
        tempCopy.clear();
        return std::string();
    }
    return tempCopy;
}

float lowBatteryThreshold()
{
    static const float value = [] {
        zowi::ConfigStore config = effectiveConfig();
        try {
            const float v = std::stof(config.get("low_battery_threshold"));
            if (v > 0.0f && v <= 100.0f) return v;
        } catch (...) {
        }
        return 50.0f;
    }();
    return value;
}

void loadLogLevel()
{
    zowi::ConfigStore config = effectiveConfig();
    g_debugLog = (config.get("log_level") == "debug");
    // The daily file has its own level (`log_file_level`, like the GUI's).
    s_logFileSeverity = zowi::severityFromLogLevel(config.get("log_file_level"));
    // Daily files older than `log_keep_days` days (CLI and GUI ones) are deleted.
    zowi::pruneOldLogs(zowi::logDirectory(), zowi::localDay(),
                       zowi::keepDaysFromConfig(config.get("log_keep_days")));
}

// Opens (or creates) the log file of one day, in append mode. Called with
// s_logFileMutex held. A failure is reported once; the command goes on without the file.
static void openDayLogFile(const std::string &day)
{
    s_logFile.close();
    s_logFile.clear();
    s_logFileDay = day;
    const std::string dir = zowi::logDirectory();
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    const std::string path = dir + "/" + zowi::logFileName("cli", day);
    s_logFile.open(path, std::ios::app);
    if (!s_logFile.is_open() && !s_logFileWarned) {
        s_logFileWarned = true;
        fprintf(stderr, "[WARN] Cannot write the CLI log file %s; the command goes on without it.\n", path.c_str());
    }
}

static void appendToLogFile(int severity, const char *level, const std::string &category, const std::string &text)
{
    if (severity < s_logFileSeverity) return;
    std::lock_guard<std::mutex> lock(s_logFileMutex);
    const std::string timestamp = zowi::localTimestamp();
    const std::string day = timestamp.substr(0, 10);
    if (day != s_logFileDay) openDayLogFile(day);   // also when the day changes while the CLI runs
    if (!s_logFile.is_open()) return;
    s_logFile << zowi::formatLogLine(timestamp, level, category, text) << '\n';
    s_logFile.flush();
}

static void cliMessageHandler(QtMsgType type, const QMessageLogContext &ctx, const QString &msg)
{
    const std::string category = (ctx.category && ctx.category[0]) ? std::string(ctx.category) : std::string();
    const std::string text = msg.toUtf8().toStdString();
    switch (type) {
    case QtDebugMsg:    appendToLogFile(0, "DEBUG", category, text); break;
    case QtWarningMsg:  appendToLogFile(2, "WARN", category, text);  break;
    case QtCriticalMsg: appendToLogFile(3, "ERROR", category, text); break;
    case QtFatalMsg:    appendToLogFile(3, "FATAL", category, text); break;
    default:            appendToLogFile(1, "INFO", category, text);  break;
    }

    switch (type) {
    case QtDebugMsg:
        if (!g_debugLog) return;
        fprintf(stderr, "[DEBUG] %s\n", msg.toUtf8().constData());
        break;
    case QtWarningMsg:
        fprintf(stderr, "[WARN] %s\n", msg.toUtf8().constData());
        break;
    case QtCriticalMsg:
        fprintf(stderr, "[ERROR] %s\n", msg.toUtf8().constData());
        break;
    case QtFatalMsg:
        fprintf(stderr, "[FATAL] %s\n", msg.toUtf8().constData());
        abort();
        break;
    default:
        fprintf(stderr, "[INFO] %s\n", msg.toUtf8().constData());
        break;
    }
}

void installLogHandler()
{
    {
        // Created at start-up if missing, as the GUI does.
        std::lock_guard<std::mutex> lock(s_logFileMutex);
        openDayLogFile(zowi::localDay());
    }
    qInstallMessageHandler(cliMessageHandler);
}

std::string trimRobotMessage(const std::string &msg)
{
    std::string trimmed = msg;
    trimmed.erase(std::remove(trimmed.begin(), trimmed.end(), '\r'), trimmed.end());
    trimmed.erase(std::remove(trimmed.begin(), trimmed.end(), '\n'), trimmed.end());
    return trimmed;
}
static void applyRobotMessageUnlocked(const zowi::RobotMessage &msg)
{
    // Identity/battery value rules live once in zowi::RobotState; here they
    // are mirrored into the CLI globals.
    const auto upd = s_robotState.apply(msg);
    if (upd.name) {
        g_robotName = s_robotState.name;
        g_dataReceived = true;
    }
    if (upd.appId) {
        g_appId = s_robotState.appId;
        g_dataReceived = true;
    }
    if (upd.battery) {
        g_battery = s_robotState.battery;
        g_dataReceived = true;
    }

    if (!msg.legacy) {
        if (msg.cmd == zowi::toChar(zowi::Command::Ack)) {
            // Software ack (&&A): command received but not yet processed.
            g_ack = true;
            g_dataReceived = true;
        } else if (msg.cmd == zowi::toChar(zowi::Command::FinalAck)) {
            // Final ack (&&F): command fully processed. While a movement
            // runs the firmware also emits one &&F per completed gait
            // cycle — g_moveSequencer counts on that.
            g_finalAck = true;
            g_dataReceived = true;
        }
    }
}

void parseRobotMessage(const zowi::RobotMessage &msg)
{
    std::lock_guard<std::mutex> lock(g_mtx);
    applyRobotMessageUnlocked(msg);
}

void onDataReceived(const std::string &data)
{
    std::lock_guard<std::mutex> lock(g_mtx);
    s_lastRobotDataAt = std::chrono::steady_clock::now();
    s_hasRobotData = true;

    if (g_debugLog) {
        std::string printable = trimRobotMessage(data);
        std::cout << "robot rx: " << printable << std::endl;
    }

    // Frame reassembly lives in the shared zowi::MessageParser; this only
    // applies the parsed messages to the global state.
    s_parser.feed(data);
    for (const auto &msg : s_parser.drain()) {
        applyRobotMessageUnlocked(msg);
        g_moveSequencer.onMessage(msg);
    }
}

long long millisSinceLastRobotData()
{
    std::lock_guard<std::mutex> lock(g_mtx);
    if (!s_hasRobotData) return -1;
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - s_lastRobotDataAt).count();
}

} // namespace zowi_cli
