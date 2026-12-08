#ifndef ZOWI_CLI_STATE_H
#define ZOWI_CLI_STATE_H

#include <string>
#include <zowi/config_store.h>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <zowi/message_parser.h>
#include <zowi/movement_sequencer.h>
#include <zowi/robot_state.h>

namespace zowi_cli {

// ── Shared global connection / robot state ───────────────────
// These globals are shared between the message parser (cli_state.cpp),
// the firmware/backend helpers (cli_util.cpp) and the command handlers
// (cli_commands.cpp). Kept here so the state lives in a single place.
extern std::mutex g_mtx;
extern std::condition_variable g_cv;
extern std::string g_robotName;
extern std::string g_appId;
extern float g_battery;
extern bool g_connected;
extern bool g_connectedOnce;
extern bool g_dataReceived;
extern bool g_ack;        // software ack (&&A)
extern bool g_finalAck;   // final ack (&&F), after EEPROM write
// Movement orchestration state machine (&&A gating, per-cycle &&F counting,
// mid-last-cycle stop). Fed from onDataReceived, driven by runMove/shell.
extern zowi::MovementSequencer g_moveSequencer;
// FirmwareInstaller (shared with GUI and future hosts) owns the upload-mode
// buffer that was previously duplicated here as g_uploadMode / g_stkBuffer.
extern std::atomic<bool> g_quit;
extern int g_stdinFd;
extern bool g_debugLog;  // true when config log_level == "debug"

// ── Constants ────────────────────────────────────────────────
// Battery percentage below which the robot counts as low: `low_battery_threshold`
// in config.json (default 50), the same key the GUI uses. Read once.
float lowBatteryThreshold();
extern const char *const kFactoryFirmwarePath;
extern const char *const kAlarmFirmwarePath;
extern const char *const kAdivinawiFirmwarePath;
extern const int kDiscoveryTimeoutMs;

void resetRobotState();

// ── Bundled files (defaults, firmware, translations) ─────────
// The CLI carries its own copy of src/config.json, the three firmwares and the
// translations (Qt resources), so an installed zowi_cli works from any folder. A file
// of the same relative path in the current folder (a source tree) wins over it.

// The program's defaults: src/config.json in the current folder, else the built-in copy.
zowi::ConfigStore compiledConfig();
// compiledConfig() with the system, environment and user layers applied.
zowi::ConfigStore effectiveConfig();
// "folder" when the defaults come from src/config.json in the current folder, else "built-in".
std::string compiledConfigSource();
// True when `relativePath` (e.g. "i18n/zowi_es_ES.json", "src/firmware/ZOWI_BASE_v2.hex")
// is in the current folder or built in.
bool bundledFileAvailable(const std::string &relativePath);
// The firmware file to upload. `requested` itself when it exists on disk. For one of the
// three bundled firmwares that is not on disk: a temporary copy of the built-in one, whose
// path also goes to `tempCopy` (the caller removes it). Empty when nothing is found.
std::string firmwareFileFor(const std::string &requested, std::string &tempCopy);

// Milliseconds since the last data chunk from the robot in this run, or -1 when none came.
long long millisSinceLastRobotData();

// Reads log_level from src/config.json and sets g_debugLog accordingly.
// Called by resetRobotState() so every command handler picks it up.
void loadLogLevel();

// Installs a Qt message handler that mirrors qWarning/qCritical/qInfo/qFatal to
// stderr and only prints qDebug output when log_level == "debug".
void installLogHandler();

std::string trimRobotMessage(const std::string &msg);

// Applies one already-parsed robot message (from zowi::MessageParser) to the
// shared global state. Caller must NOT hold g_mtx.
void parseRobotMessage(const zowi::RobotMessage &msg);

// Incoming-data callback for the Bluetooth backends. Feeds the shared
// zowi::MessageParser (which owns frame reassembly) and applies each parsed
// message to the global state.
void onDataReceived(const std::string &data);

} // namespace zowi_cli

#endif // ZOWI_CLI_STATE_H
