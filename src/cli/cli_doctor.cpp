// `zowi_cli doctor`: gathers the facts of this machine and this installation.
// The rules that turn them into OK / WARN / FAIL live in zowi::diagnostics (core).
// Read-only: nothing is installed, changed or repaired here.

#include "cli_commands.h"
#include "cli_network.h"
#include "cli_state.h"

#include <zowi/update_check.h>

#include <QCoreApplication>

#include <zowi/config_store.h>
#include <zowi/diagnostics.h>
#include <zowi/session_store.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#ifdef ZOWI_HAVE_NATIVE_BT
#include <native_bluetooth_backend.h>
#endif

#ifdef ZOWI_HAVE_SERIAL
#ifdef _WIN32
#include <win_serial_backend.h>
using SerialBackend = zowi::WinSerialBackend;
#else
#include <serial_bluetooth_backend.h>
using SerialBackend = zowi::SerialBluetoothBackend;
#endif
#endif

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#include <grp.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <cstdio>
#endif

namespace zowi_cli {

namespace {

namespace fs = std::filesystem;

#ifndef _WIN32

// Runs a fixed shell command (no user input) and returns its output. `status` gets the
// exit code, 127 when the program is not installed. nullopt when the shell cannot start.
std::optional<std::string> commandOutput(const std::string &command, int &status)
{
    FILE *pipe = popen((command + " 2>/dev/null").c_str(), "r");
    if (!pipe) return std::nullopt;
    std::string out;
    char buffer[256];
    while (std::fgets(buffer, sizeof buffer, pipe)) out += buffer;
    const int rc = pclose(pipe);
    status = WIFEXITED(rc) ? WEXITSTATUS(rc) : -1;
    return out;
}

// Single-quotes a path for the shell.
std::string shellQuote(const std::string &text)
{
    std::string out = "'";
    for (const char c : text) {
        if (c == '\'') out += "'\\''";
        else out += c;
    }
    return out + "'";
}

// True when the service is active; nullopt when systemctl is not available.
std::optional<bool> bluetoothServiceRunning()
{
    int status = 0;
    const auto out = commandOutput("systemctl is-active bluetooth", status);
    if (!out || status == 127) return std::nullopt;
    return out->find("active") == 0;
}

// True when at least one adapter is listed under /sys/class/bluetooth.
std::optional<bool> bluetoothAdapterPresent()
{
    std::error_code ec;
    if (!fs::is_directory("/sys/class/bluetooth", ec)) return false;
    return fs::directory_iterator("/sys/class/bluetooth", ec) != fs::directory_iterator();
}

// True when rfkill blocks Bluetooth (soft or hard); nullopt when rfkill is not installed.
std::optional<bool> bluetoothBlocked()
{
    int status = 0;
    const auto out = commandOutput("rfkill list bluetooth", status);
    if (!out || status == 127) return std::nullopt;
    return out->find("blocked: yes") != std::string::npos;
}

// True when the binary has cap_net_admin; nullopt when getcap is not installed.
std::optional<bool> binaryHasCapNetAdmin(const std::string &binary)
{
    int status = 0;
    const auto out = commandOutput("getcap " + shellQuote(binary), status);
    if (!out || status == 127) return std::nullopt;
    return out->find("cap_net_admin") != std::string::npos;
}

// True when the user is in the dialout group (primary or supplementary); nullopt when
// the group database cannot be read.
std::optional<bool> inDialoutGroup()
{
    const ::group *grp = ::getgrnam("dialout");
    if (!grp) return false;
    if (::getegid() == grp->gr_gid) return true;
    std::vector<::gid_t> groups(static_cast<std::size_t>(::getgroups(0, nullptr)));
    if (groups.empty()) return false;
    groups.resize(static_cast<std::size_t>(::getgroups(static_cast<int>(groups.size()), groups.data())));
    for (const auto gid : groups)
        if (gid == grp->gr_gid) return true;
    return false;
}

bool isWritable(const std::string &path)
{
    return ::access(path.c_str(), W_OK) == 0;
}

#else // Windows: only the radio is checked (see gatherFacts); the BlueZ and dialout facts do not exist.

std::optional<bool> bluetoothServiceRunning() { return std::nullopt; }
std::optional<bool> bluetoothAdapterPresent() { return std::nullopt; }
std::optional<bool> bluetoothBlocked() { return std::nullopt; }
std::optional<bool> binaryHasCapNetAdmin(const std::string &) { return std::nullopt; }
std::optional<bool> inDialoutGroup() { return std::nullopt; }

// The same test the Bluetooth backend uses before connecting: an adapter is present
// and its radio is on. nullopt when the backend is not built in.
std::optional<bool> windowsRadioAvailable()
{
#ifdef ZOWI_HAVE_NATIVE_BT
    return zowi::NativeBluetoothBackend::hasAdapter();
#else
    return std::nullopt;
#endif
}

bool isWritable(const std::string &path)
{
    return _access(path.c_str(), 2) == 0;   // 2 = write permission
}

#endif

std::vector<std::string> serialPorts()
{
#ifdef ZOWI_HAVE_SERIAL
    return SerialBackend::listSerialPorts();
#else
    return {};
#endif
}

// Parses a file and tells whether it holds a JSON object.
bool holdsJsonObject(const std::string &path)
{
    std::ifstream file(path);
    if (!file.is_open()) return false;
    try {
        return nlohmann::json::parse(file).is_object();
    } catch (...) {
        return false;
    }
}

zowi::diagnostics::FileFact dataFile(const std::string &label, const std::string &path)
{
    zowi::diagnostics::FileFact fact;
    fact.label = label;
    fact.path = path;
    std::error_code ec;
    fact.exists = fs::exists(path, ec);
    if (fact.exists) {
        fact.validJson = holdsJsonObject(path);
        fact.writable = isWritable(path);
    } else {
        fact.writable = isWritable(fs::path(path).parent_path().string());
    }
    return fact;
}

zowi::diagnostics::Facts gatherFacts()
{
    zowi::diagnostics::Facts facts;

    // Bluetooth
    facts.bluetooth.serviceRunning = bluetoothServiceRunning();
    facts.bluetooth.adapterPresent = bluetoothAdapterPresent();
    facts.bluetooth.blocked = bluetoothBlocked();
    std::error_code ec;
    const fs::path self = fs::read_symlink("/proc/self/exe", ec);
    facts.bluetooth.binaryPath = ec ? std::string() : self.string();
    facts.bluetooth.capNetAdmin = binaryHasCapNetAdmin(facts.bluetooth.binaryPath);
#ifdef _WIN32
    facts.bluetooth.usesBlueZ = false;
    facts.bluetooth.radioAvailable = windowsRadioAvailable();
    facts.bluetooth.capabilityApplies = false;
    facts.usb.portsCanBeOpenedByCheck = false;
#endif

    // USB
    facts.usb.ports = serialPorts();
    for (const auto &port : facts.usb.ports) {
#ifdef _WIN32
        (void)port;
#else
        if (::access(port.c_str(), R_OK | W_OK) != 0) facts.usb.notOpenable.push_back(port);
#endif
    }
    facts.usb.inDialoutGroup = inDialoutGroup();

    // Config: the defaults, from the current folder (a source tree) or the built-in copy.
    facts.config.compiledReadable = !compiledConfig().keys().empty();
    zowi::ConfigStore store = effectiveConfig();
    facts.config.layers = store.layerStatus();
    facts.config.environmentAllowed = store.getBool("allow_environment_config");
    facts.config.ignored = store.ignoredOverrides();
    facts.config.logLevel = store.get("log_level");
    facts.config.logFileLevel = store.get("log_file_level");
    facts.config.logKeepDays = store.get("log_keep_days");
    facts.config.lowBatteryThreshold = store.get("low_battery_threshold");

    // Data: the session file sits in the configuration folder; the other two next to it.
    zowi::SessionStore session("ZowiDesktop", "ZowiApp");
    const std::string sessionPath = session.filePath();
    const std::string dir = fs::path(sessionPath).parent_path().string();
    facts.data.files.push_back(dataFile("session", sessionPath));
    facts.data.files.push_back(dataFile("ranking", dir + "/ZowiRanking.json"));
    facts.data.files.push_back(dataFile("achievements", dir + "/ZowiAchievements.json"));
    const std::vector<std::string> assets = {
        "i18n/zowi_bg_BG.json", "i18n/zowi_ca_ES.json", "i18n/zowi_de_DE.json",
        "i18n/zowi_en_US.json", "i18n/zowi_va_ES.json", "i18n/zowi_es_ES.json", "i18n/zowi_fr_FR.json",
        "i18n/zowi_it_IT.json", "i18n/zowi_pt_PT.json", "i18n/zowi_ru_RU.json",
        "src/firmware/ZOWI_BASE_v2.hex", "src/firmware/ZOWI_Alarm_v2.hex",
        "src/firmware/ZOWI_Adivinawi_v2.hex",
    };
    for (const auto &asset : assets) {
        if (!bundledFileAvailable(asset)) facts.data.missingAssets.push_back(asset);
    }

    // Robot: the registration saved in the session.
    facts.robot.registered = !session.getString("activeZowiDeviceAddress").empty();
    facts.robot.name = session.getString("activeZowiName");
    facts.robot.transport = session.getString("activeZowiTransport");
    facts.robot.appId = session.getString("activeZowiAppId");
    if (session.contains("activeZowiBattery")) facts.robot.battery = session.getInt("activeZowiBattery");
    if (const auto threshold = zowi::diagnostics::lowBatteryThresholdFrom(facts.config.lowBatteryThreshold))
        facts.robot.lowBatteryThreshold = *threshold;

    return facts;
}

} // namespace

std::vector<zowi::diagnostics::Check> currentDoctorChecks()
{
    return zowi::diagnostics::runChecks(gatherFacts());
}

// --network: asks the update servers whether they answer (one request each, a timeout of 8 s).
zowi::diagnostics::NetworkFacts networkFacts(int argc, char **argv)
{
    QCoreApplication qtApp(argc, argv);
    zowi::diagnostics::NetworkFacts net;
    net.githubReachable = httpGet(zowi::githubLatestReleaseUrl(), 8000).answered;
    const UpdateSource where = detectUpdateSource();
    if (!where.source.empty() && where.source != "github") {
        net.eduTicTacApplies = true;
        net.eduTicTacReachable = httpGet(zowi::packagesIndexUrl(where.source), 8000).answered;
    }
    return net;
}

int runDoctor(int argc, char **argv, const DoctorArgs &a)
{
    auto facts = gatherFacts();
    if (a.network) facts.network = networkFacts(argc, argv);
    const auto checks = zowi::diagnostics::runChecks(facts);
    if (a.json) {
        std::cout << zowi::diagnostics::toJson(checks) << std::endl;
    } else {
        std::cout << zowi::diagnostics::formatText(checks);
    }
    return zowi::diagnostics::exitCode(checks);
}

} // namespace zowi_cli
