#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <zowi/config_store.h>

// `zowi_cli doctor`: read-only checks of the machine, the configuration, the saved
// data and the robot. Qt-free. The platform gathers the facts (CLI probes, see
// src/cli/cli_doctor.cpp); this module decides the level of each check, so the
// rules can be tested with made-up facts and no hardware.
namespace zowi::diagnostics {

enum class Level { Ok, Warn, Fail, NotApplicable };

// "ok", "warn", "fail", "n/a" (the text form, also used in --json).
std::string levelName(Level level);

struct Check {
    std::string id;       // "bluetooth.adapter", "usb.access", "data.session", ...
    std::string group;    // "Bluetooth", "USB", "Config", "Data", "Robot"
    Level level = Level::Ok;
    std::string message;  // one line, what was found
    std::string hint;     // what to do (empty when Ok)
};

// Facts about the Bluetooth link. An empty optional means "could not check".
struct BluetoothFacts {
    // Linux (BlueZ): the service, the adapter and rfkill are checked.
    // Windows: only the radio is checked (radioAvailable), and the capability
    // check does not apply.
    bool usesBlueZ = true;
    std::optional<bool> serviceRunning;  // bluetoothd (BlueZ) is active
    std::optional<bool> adapterPresent;  // an adapter is listed in the system
    std::optional<bool> blocked;         // rfkill blocks Bluetooth (soft or hard)
    std::optional<bool> radioAvailable;  // Windows: an adapter is present and turned on
    bool capabilityApplies = true;       // false where no capability is needed (Windows)
    std::optional<bool> capNetAdmin;     // the CLI binary has cap_net_admin
    std::string binaryPath;              // used in the hint for cap_net_admin
};

struct UsbFacts {
    std::vector<std::string> ports;       // serial ports found (/dev/ttyUSB*, /dev/ttyACM*, COM*)
    std::vector<std::string> notOpenable; // the ports this user cannot open
    std::optional<bool> inDialoutGroup;   // the user belongs to the dialout group
    // False on Windows: the check does not open the ports, because opening a serial
    // port there raises DTR, which can reset the robot.
    bool portsCanBeOpenedByCheck = true;
};

struct FileFact {
    std::string label;      // "session", "ranking", "achievements"
    std::string path;
    bool exists = false;
    bool validJson = false; // meaningful only when the file exists
    // The file is writable when it exists; when it does not, its folder is.
    bool writable = false;
};

struct DataFacts {
    std::vector<FileFact> files;
    std::vector<std::string> missingAssets;  // locales and firmware files not found
};

// Configuration as the CLI sees it. `store` is loaded and has the overrides applied.
struct ConfigFacts {
    bool compiledReadable = false;      // src/config.json could be read
    ConfigLayerStatus layers;           // which layer files exist and whether the user one is on
    bool environmentAllowed = false;    // allow_environment_config is in effect
    std::vector<IgnoredOverride> ignored;
    std::string logLevel;               // config value, may be empty
    std::string logFileLevel;           // config value, may be empty
    std::string logKeepDays;            // config value, may be empty
    std::string lowBatteryThreshold;    // config value, may be empty
};

struct RobotFacts {
    bool registered = false;
    std::string name;
    std::string transport;
    std::string appId;
    std::optional<int> battery;         // last known battery in percent
    double lowBatteryThreshold = 50.0;  // the value in effect (see lowBatteryThresholdFrom)
};

// Reachability of the update servers (`doctor --network` only).
struct NetworkFacts {
    bool githubReachable = false;     // the GitHub API answered (any HTTP answer)
    bool eduTicTacApplies = false;    // this system has an apt suite to check
    bool eduTicTacReachable = false;  // the EduTicTac package index answered
};

struct Facts {
    BluetoothFacts bluetooth;
    UsbFacts usb;
    ConfigFacts config;
    DataFacts data;
    RobotFacts robot;
    std::optional<NetworkFacts> network;   // absent unless --network was given
};

// Value of low_battery_threshold when valid (more than 0 and at most 100).
std::optional<double> lowBatteryThresholdFrom(const std::string &text);

// Log levels that config log_level accepts (as in CONFIG_HOWTO).
bool isKnownLogLevel(const std::string &name);

// The checks, in display order.
std::vector<Check> runChecks(const Facts &facts);

// 0 when everything is ok (or not applicable), 1 when there are warnings only,
// 2 when at least one check fails.
int exitCode(const std::vector<Check> &checks);

// The human-readable report, grouped, with a "fix:" line under each warning and failure.
std::string formatText(const std::vector<Check> &checks);

// JSON report: {"schema": 1, "exit_code": N, "checks": [{id, group, level, message, hint}]}.
// The schema number changes only if the shape changes.
std::string toJson(const std::vector<Check> &checks);

} // namespace zowi::diagnostics
