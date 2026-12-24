#include <zowi/diagnostics.h>
#include <zowi/app_logs.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <iterator>
#include <nlohmann/json.hpp>

namespace zowi::diagnostics {

namespace {

Check make(const char *id, const char *group, Level level, std::string message, std::string hint = std::string())
{
    Check c;
    c.id = id;
    c.group = group;
    c.level = level;
    c.message = std::move(message);
    c.hint = std::move(hint);
    return c;
}

std::string join(const std::vector<std::string> &items, const char *separator = ", ")
{
    std::string out;
    for (const auto &item : items) {
        if (!out.empty()) out += separator;
        out += item;
    }
    return out;
}

std::string lowerCopy(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

std::string padRight(std::string s, std::size_t width)
{
    if (s.size() < width) s.append(width - s.size(), ' ');
    return s;
}

std::string upperCopy(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::toupper(c); });
    return s;
}

// Folder part of a path ("/a/b/c.json" -> "/a/b"); the path itself when it has no slash.
std::string folderOf(const std::string &path)
{
    const auto slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(0, slash);
}

const char *kDialoutHint =
    "sudo usermod -aG dialout $USER, then log out and log in again (the USB port needs the dialout group).";

std::vector<Check> bluetoothChecks(const BluetoothFacts &bt)
{
    std::vector<Check> out;
    const auto &present = bt.adapterPresent;
    const auto &service = bt.serviceRunning;
    const auto &blocked = bt.blocked;

    if (!bt.usesBlueZ) {
        const auto &radio = bt.radioAvailable;
        if (radio && !*radio) {
            out.push_back(make("bluetooth.adapter", "Bluetooth", Level::Fail,
                               "Bluetooth is not available: no adapter, or it is turned off",
                               "Turn Bluetooth on in Windows (Settings > Bluetooth & devices), or plug in an adapter."));
        } else if (!radio) {
            out.push_back(make("bluetooth.adapter", "Bluetooth", Level::Warn,
                               "Could not check the Bluetooth radio",
                               "Check that the Bluetooth radio appears in Windows (Settings > Bluetooth & devices)."));
        } else {
            out.push_back(make("bluetooth.adapter", "Bluetooth", Level::Ok,
                               "Adapter present and turned on"));
        }
    } else if (present && !*present) {
        out.push_back(make("bluetooth.adapter", "Bluetooth", Level::Fail,
                           "No Bluetooth adapter found",
                           "Plug in a Bluetooth adapter, or turn on the built-in one in the BIOS or system settings."));
    } else if (service && !*service) {
        out.push_back(make("bluetooth.adapter", "Bluetooth", Level::Fail,
                           "The Bluetooth service (bluetoothd) is not running",
                           "sudo systemctl start bluetooth"));
    } else if (blocked && *blocked) {
        out.push_back(make("bluetooth.adapter", "Bluetooth", Level::Fail,
                           "Bluetooth is blocked (rfkill)",
                           "sudo rfkill unblock bluetooth"));
    } else if (!present || !service || !blocked) {
        out.push_back(make("bluetooth.adapter", "Bluetooth", Level::Warn,
                           "Could not check the Bluetooth adapter",
                           "The checks use systemctl, rfkill and /sys/class/bluetooth; install the ones that are missing."));
    } else {
        out.push_back(make("bluetooth.adapter", "Bluetooth", Level::Ok,
                           "Adapter present, service running, not blocked"));
    }

    if (!bt.capabilityApplies) {
        out.push_back(make("bluetooth.flashing", "Bluetooth", Level::NotApplicable,
                           "Not needed on this system"));
    } else if (!bt.capNetAdmin) {
        out.push_back(make("bluetooth.flashing", "Bluetooth", Level::Warn,
                           "Could not check the capabilities of the CLI binary",
                           "Install the libcap tools (getcap and setcap)."));
    } else if (*bt.capNetAdmin) {
        out.push_back(make("bluetooth.flashing", "Bluetooth", Level::Ok,
                           "The CLI can flash over Bluetooth without sudo"));
    } else {
        const std::string binary = bt.binaryPath.empty() ? "<path to zowi_cli>" : bt.binaryPath;
        out.push_back(make("bluetooth.flashing", "Bluetooth", Level::Warn,
                           "Flashing over Bluetooth needs cap_net_admin on the CLI binary",
                           "sudo setcap cap_net_admin+ep " + binary));
    }
    return out;
}

std::vector<Check> usbChecks(const UsbFacts &usb)
{
    std::vector<Check> out;
    if (usb.ports.empty()) {
        out.push_back(make("usb.ports", "USB", Level::Ok,
                           "No USB serial port connected (only needed for USB)"));
        out.push_back(make("usb.access", "USB", Level::NotApplicable, "No port to check"));
        return out;
    }
    out.push_back(make("usb.ports", "USB", Level::Ok, "Found: " + join(usb.ports)));

    if (!usb.portsCanBeOpenedByCheck) {
        out.push_back(make("usb.access", "USB", Level::Ok,
                           "Listed by the system (not opened by the check: opening a port can reset the robot)"));
    } else if (!usb.notOpenable.empty()) {
        out.push_back(make("usb.access", "USB", Level::Fail,
                           "Cannot open " + join(usb.notOpenable), kDialoutHint));
    } else if (usb.inDialoutGroup && !*usb.inDialoutGroup) {
        out.push_back(make("usb.access", "USB", Level::Warn,
                           "You are not in the dialout group", kDialoutHint));
    } else {
        out.push_back(make("usb.access", "USB", Level::Ok, "The ports can be opened"));
    }
    return out;
}

std::vector<Check> configChecks(const ConfigFacts &cfg)
{
    std::vector<Check> out;
    if (!cfg.compiledReadable) {
        out.push_back(make("config.compiled", "Config", Level::Fail,
                           "The program's defaults (config.json) cannot be read",
                           "Reinstall ZowiDesktop. In a source folder, check that src/config.json is valid JSON."));
    } else {
        out.push_back(make("config.compiled", "Config", Level::Ok, "src/config.json readable"));
    }

    const auto &layers = cfg.layers;
    const std::string summary =
        std::string("System file: ") + (layers.systemFound ? "found" : "not found") +
        "; user file: " +
        (!layers.userFound ? "not found" : layers.userAllowed ? "in effect" : "off (allow_user_config is false)") +
        "; environment: " + (cfg.environmentAllowed ? "in effect" : "off");
    if (!cfg.ignored.empty()) {
        std::vector<std::string> keys;
        for (const auto &item : cfg.ignored) keys.push_back(item.key);
        out.push_back(make("config.layers", "Config", Level::Warn,
                           summary + ". Set but without effect: " + join(keys),
                           "Run zowi_cli config sources to see where each value comes from."));
    } else {
        out.push_back(make("config.layers", "Config", Level::Ok, summary));
    }

    std::vector<std::string> problems;
    if (!cfg.logLevel.empty() && !isKnownLogLevel(cfg.logLevel))
        problems.push_back("log_level '" + cfg.logLevel + "' is not known");
    if (!cfg.logFileLevel.empty() && !isKnownLogLevel(cfg.logFileLevel))
        problems.push_back("log_file_level '" + cfg.logFileLevel + "' is not known");
    if (!cfg.logKeepDays.empty() && keepDaysFromConfig(cfg.logKeepDays, -1) < 0)
        problems.push_back("log_keep_days '" + cfg.logKeepDays + "' must be a whole number, 0 or more");
    if (!cfg.lowBatteryThreshold.empty() && !lowBatteryThresholdFrom(cfg.lowBatteryThreshold))
        problems.push_back("low_battery_threshold '" + cfg.lowBatteryThreshold + "' must be more than 0 and at most 100");
    if (problems.empty()) {
        out.push_back(make("config.values", "Config", Level::Ok, "Values in range"));
    } else {
        out.push_back(make("config.values", "Config", Level::Warn, join(problems, "; "),
                           "The allowed values are described in docs/project/CONFIG_HOWTO.md."));
    }
    return out;
}

std::vector<Check> dataChecks(const DataFacts &data)
{
    std::vector<Check> out;
    for (const auto &file : data.files) {
        const std::string id = "data." + file.label;
        if (!file.exists) {
            if (file.writable) {
                out.push_back(make(id.c_str(), "Data", Level::Ok,
                                   "Not created yet (normal before the first use)"));
            } else {
                out.push_back(make(id.c_str(), "Data", Level::Warn,
                                   "The folder cannot be written, so the file cannot be created",
                                   "Check the permissions of " + folderOf(file.path) + "."));
            }
        } else if (!file.validJson) {
            out.push_back(make(id.c_str(), "Data", Level::Fail,
                               "The file is not valid JSON: " + file.path,
                               "Keep a copy of the file and delete it; the program starts it again on the next use."));
        } else if (!file.writable) {
            out.push_back(make(id.c_str(), "Data", Level::Fail,
                               "The file cannot be written: " + file.path,
                               "Check its permissions."));
        } else {
            out.push_back(make(id.c_str(), "Data", Level::Ok, "Valid and writable"));
        }
    }

    if (data.missingAssets.empty()) {
        out.push_back(make("data.assets", "Data", Level::Ok, "Locales and firmware files found"));
    } else {
        out.push_back(make("data.assets", "Data", Level::Warn,
                           "Not found: " + join(data.missingAssets),
                           "Reinstall ZowiDesktop."));
    }
    return out;
}

std::vector<Check> networkChecks(const NetworkFacts &net)
{
    std::vector<Check> out;
    if (net.githubReachable) {
        out.push_back(make("network.github", "Network", Level::Ok, "GitHub answered"));
    } else {
        out.push_back(make("network.github", "Network", Level::Warn,
                           "GitHub did not answer",
                           "Check the internet connection, and any proxy or firewall. Without it, version --check cannot find new versions."));
    }
    if (!net.eduTicTacApplies) {
        out.push_back(make("network.edutictac", "Network", Level::NotApplicable,
                           "This system has no apt suite to check"));
    } else if (net.eduTicTacReachable) {
        out.push_back(make("network.edutictac", "Network", Level::Ok, "The EduTicTac package index answered"));
    } else {
        out.push_back(make("network.edutictac", "Network", Level::Warn,
                           "The EduTicTac package index did not answer",
                           "Check the internet connection, and the apt sources of this system."));
    }
    return out;
}

std::vector<Check> robotChecks(const RobotFacts &robot)
{
    std::vector<Check> out;
    if (!robot.registered) {
        out.push_back(make("robot.registered", "Robot", Level::Ok,
                           "No robot registered yet (use zowi_cli scan, then zowi_cli connect)"));
        return out;
    }
    const std::string threshold = std::to_string(static_cast<int>(robot.lowBatteryThreshold));
    std::string message = "Registered: " + (robot.name.empty() ? std::string("(no name)") : robot.name) +
                          " on " + (robot.transport.empty() ? std::string("an unknown transport") : robot.transport) +
                          ". App ID " + (robot.appId.empty() ? std::string("unknown") : robot.appId) + ". ";
    if (!robot.battery) {
        out.push_back(make("robot.registered", "Robot", Level::Ok, message + "No battery read yet."));
    } else if (*robot.battery < robot.lowBatteryThreshold) {
        out.push_back(make("robot.registered", "Robot", Level::Warn,
                           message + "Last known battery " + std::to_string(*robot.battery) +
                           "% is below the low-battery threshold (" + threshold + "%).",
                           "Charge Zowi before using it."));
    } else {
        out.push_back(make("robot.registered", "Robot", Level::Ok,
                           message + "Last known battery " + std::to_string(*robot.battery) + "%."));
    }
    return out;
}

} // namespace

std::string levelName(Level level)
{
    switch (level) {
    case Level::Ok: return "ok";
    case Level::Warn: return "warn";
    case Level::Fail: return "fail";
    case Level::NotApplicable: return "n/a";
    }
    return "ok";
}

std::optional<double> lowBatteryThresholdFrom(const std::string &text)
{
    try {
        std::size_t used = 0;
        const double value = std::stod(text, &used);
        if (used != text.size()) return std::nullopt;
        if (value > 0.0 && value <= 100.0) return value;
    } catch (...) {
    }
    return std::nullopt;
}

bool isKnownLogLevel(const std::string &name)
{
    const std::string v = lowerCopy(name);
    return v == "debug" || v == "info" || v == "warn" || v == "warning" || v == "error";
}

std::vector<Check> runChecks(const Facts &facts)
{
    std::vector<Check> out;
    auto append = [&out](std::vector<Check> more) {
        out.insert(out.end(), std::make_move_iterator(more.begin()), std::make_move_iterator(more.end()));
    };
    append(bluetoothChecks(facts.bluetooth));
    append(usbChecks(facts.usb));
    append(configChecks(facts.config));
    append(dataChecks(facts.data));
    append(robotChecks(facts.robot));
    if (facts.network) append(networkChecks(*facts.network));
    return out;
}

int exitCode(const std::vector<Check> &checks)
{
    bool warn = false;
    for (const auto &c : checks) {
        if (c.level == Level::Fail) return 2;
        if (c.level == Level::Warn) warn = true;
    }
    return warn ? 1 : 0;
}

std::string formatText(const std::vector<Check> &checks)
{
    std::string out = "zowi_cli doctor\n";
    std::string group;
    int warnings = 0, failures = 0;
    for (const auto &c : checks) {
        if (c.group != group) {
            group = c.group;
            out += "\n" + group + "\n";
        }
        if (c.level == Level::Warn) ++warnings;
        if (c.level == Level::Fail) ++failures;

        const std::string tag = padRight("[" + upperCopy(levelName(c.level)) + "]", 7);
        out += "  " + tag + padRight(c.id, 20) + c.message + "\n";
        if (!c.hint.empty() && (c.level == Level::Warn || c.level == Level::Fail))
            out += "           fix: " + c.hint + "\n";
    }
    const int code = exitCode(checks);
    out += "\nResult: " + std::to_string(failures) + " failure(s), " + std::to_string(warnings) +
           " warning(s). Exit code " + std::to_string(code) + ".\n";
    return out;
}

std::string toJson(const std::vector<Check> &checks)
{
    nlohmann::json list = nlohmann::json::array();
    for (const auto &c : checks) {
        list.push_back({{"id", c.id},
                        {"group", c.group},
                        {"level", levelName(c.level)},
                        {"message", c.message},
                        {"hint", c.hint}});
    }
    nlohmann::json doc = {{"schema", 1}, {"exit_code", exitCode(checks)}, {"checks", list}};
    // Messages may quote the robot's name (bytes from the wire): invalid UTF-8 is
    // replaced (U+FFFD) instead of throwing.
    return doc.dump(2, ' ', false, nlohmann::json::error_handler_t::replace);
}

} // namespace zowi::diagnostics
