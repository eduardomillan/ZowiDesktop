#include "cli_commands.h"
#include <zowi/achievements.h>
#include <zowi/ranking_store.h>
#include "cli_state.h"
#include "cli_util.h"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>
#include <sstream>
#include <zowi/config_store.h>
#include <zowi/app_logs.h>
#include <zowi/connection_rules.h>
#include "line_editor.h"
#include <vector>
#include <algorithm>
#include <array>
#include <csignal>
#include <chrono>
#include <thread>
#include <mutex>
#ifndef _WIN32
#include <unistd.h>
#else
#include <io.h>
#define isatty _isatty
#endif

#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <QFile>
#include <QString>

#include <zowi/session_store.h>
#include <zowi/transport_constants.h>
#include <zowi/translation_engine.h>
#include <zowi/config_store.h>
#include <zowi/robot_commands.h>
#include <zowi/protocol.h>
#include <zowi/calibration_session.h>
#ifndef _WIN32
#include <qt_bluetooth_backend.h>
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

namespace zowi_cli {

// TB13: over USB the robot that answers must be the registered one. Compares the
// name it reports with the registered name; on a mismatch prints a clear error
// and returns false, so the caller disconnects without sending anything. Nothing
// is checked for Bluetooth (the address already identifies the robot), when no
// Zowi is registered, when the robot does not report a name in time, or when either name
// was never written (blank memory).
bool usbIdentityOk(QCoreApplication &qtApp, zowi::BluetoothApi &bt, bool isUsb, int timeoutMs)
{
    if (!isUsb) return true;
    zowi::SessionStore session("ZowiDesktop", "ZowiApp");
    const std::string regName = session.getString("activeZowiName");
    if (session.getString("activeZowiDeviceAddress").empty() || regName.empty()) return true;
    if (!waitForRobotIdentity(qtApp, bt, timeoutMs)) return true;
    std::string found;
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        found = g_robotName;
    }
    // A name that was never written (a board just flashed) cannot tell robots apart.
    if (found.empty() || found == regName || zowi::isUnwrittenRobotName(found) || zowi::isUnwrittenRobotName(regName)) return true;
    std::cerr << "Error: a different robot answered on the USB port: \"" << found
              << "\", but the registered Zowi is \"" << regName << "\".\n"
              << "Nothing was sent. Plug in the registered robot, or forget it and register "
                 "this one (zowi_cli session clear, then zowi_cli connect)." << std::endl;
    return false;
}

int runSession(const SessionArgs &a)
{
    zowi::SessionStore store("ZowiDesktop", "ZowiApp");

    if (a.get) {
        if (store.contains(a.getKey)) {
            std::cout << store.getRaw(a.getKey) << std::endl;
        } else {
            std::cerr << "Key not found: " << a.getKey << std::endl;
            return 1;
        }
    } else if (a.set) {
        if (a.setValue == "true" || a.setValue == "false") {
            store.setBool(a.setKey, a.setValue == "true");
        } else {
            try {
                int intVal = std::stoi(a.setValue);
                store.setInt(a.setKey, intVal);
            } catch (...) {
                store.setString(a.setKey, a.setValue);
            }
        }
        std::cout << "OK" << std::endl;
    } else if (a.list) {
        for (const auto &k : store.keys()) {
            std::cout << k << "=" << store.getRaw(k) << std::endl;
        }
    } else if (a.clear) {
        for (const auto &k : store.keys()) {
            store.removeKey(k);
        }
        std::cout << "Session cleared." << std::endl;
    }
    return 0;
}

int runRanking(const RankingArgs &a)
{
    zowi::RankingStore ranking;  // own file (ZowiRanking.json), not the session

    if (a.clear) {
        if (a.player == "all") {
            ranking.clear();
            std::cout << "Cleared the whole ranking." << std::endl;
            return 0;
        }
        const int number = zowi::RankingStore::parseNumber(a.player);
        if (number == 0) {
            std::cerr << "Invalid player '" << a.player << "' (use Player-123, 123 or all)." << std::endl;
            return 1;
        }
        if (!ranking.removePlayer(number)) {
            std::cerr << "Player not found: " << zowi::RankingStore::displayName(number) << std::endl;
            return 1;
        }
        std::cout << "Removed " << zowi::RankingStore::displayName(number) << "." << std::endl;
        return 0;
    }

    const auto players = ranking.players();
    if (players.empty()) {
        std::cout << "(empty)" << std::endl;
        return 0;
    }
    const int active = ranking.activePlayer();
    for (const auto &p : players) {
        std::cout << p.position << ". " << zowi::RankingStore::displayName(p.number)
                  << " - " << p.total << " pts"
                  << "  (Says " << p.zowiSays << ", Mouths " << p.mouths << ", Timeline " << p.timeline << ")"
                  << (p.number == active ? "  [active]" : "") << std::endl;
    }
    return 0;
}

// An administrator switch kept in the session file (read by the app at start-up and again whenever the file changes):
// "true" / "false", or empty for "no choice, use the config default". With no
// `state` it only shows the current choice.
static int runAdminSwitch(const std::string &key, const std::string &label,
                          const std::string &state, const char *configKey)
{
    zowi::SessionStore store("ZowiDesktop", "ZowiApp");
    if (state.empty()) {
        const std::string v = store.getString(key);
        std::cout << label << ": " << (v == "true" ? "on" : v == "false" ? "off" : "default")
                  << (v.empty() && configKey ? std::string(" (config ") + configKey + ")" : "") << std::endl;
        return 0;
    }
    std::string value;
    if (state == "on") value = "true";
    else if (state == "off") value = "false";
    else if (state != "default") {
        std::cerr << "Use on, off or default (got '" << state << "')." << std::endl;
        return 1;
    }
    if (value.empty()) store.removeKey(key);   // "default": no choice left in the file
    else store.setString(key, value);
    std::cout << label << ": " << state << ". A running app picks it up by itself."
              << std::endl;
    return 0;
}

int runAchievements(const AchievementsArgs &a)
{
    if (a.layer)
        return runAdminSwitch("adminAchievementsEnabled", "Achievements layer", a.layerState, "achievements_enabled");
    if (a.locking)
        return runAdminSwitch("adminAchievementsLockContent", "Content locking", a.lockingState, "achievements_lock_content");
    zowi::AchievementsStore store;  // own file (ZowiAchievements.json), not the session

    if (a.reset) {
        store.reset();
        std::cout << "Achievements reset to the initial state." << std::endl;
        return 0;
    }
    if (a.lock) {
        if (!zowi::AchievementsStore::isKnown(a.id)) {
            std::cerr << "Unknown achievement '" << a.id << "'. Run 'zowi_cli achievements list' for the ids." << std::endl;
            return 1;
        }
        std::cout << (store.lock(a.id) ? "Locked " : "Already locked: ") << a.id << "." << std::endl;
        return 0;
    }
    if (a.unlock) {
        if (a.id == "all") {
            std::cout << "Unlocked " << store.unlockAll() << " achievements." << std::endl;
            return 0;
        }
        if (!zowi::AchievementsStore::isKnown(a.id)) {
            std::cerr << "Unknown achievement '" << a.id << "'. Run 'zowi_cli achievements list' for the ids." << std::endl;
            return 1;
        }
        std::cout << (store.unlock(a.id) ? "Unlocked " : "Already unlocked: ") << a.id << "." << std::endl;
        return 0;
    }

    const auto all = store.list();
    std::cout << "=== Achievements (" << store.unlockedCount() << "/" << all.size() << " unlocked) ===" << std::endl;
    for (const auto &item : all) {
        std::cout << (item.unlocked ? "[x] " : "[ ] ") << item.id
                  << "  (" << zowi::achievementTypeName(item.type) << ")" << std::endl;
    }
    return 0;
}

int runProjects(const ProjectsArgs &a)
{
    if (a.quizWait)
        return runAdminSwitch("adminQuizBlocking", "Quiz waiting time", a.quizWaitState, nullptr);
    static const std::string kSuffix = "_project_quiz_blockade";
    zowi::SessionStore store("ZowiDesktop", "ZowiApp");

    if (a.unblock) {
        // Project ids compiled in from projects/index.json (comma separated, in order).
        std::vector<std::string> ids;
        {
            std::stringstream list(ZOWI_PROJECT_IDS);
            std::string id;
            while (std::getline(list, id, ',')) if (!id.empty()) ids.push_back(id);
        }
        if (a.id != "all" && std::find(ids.begin(), ids.end(), a.id) == ids.end()) {
            std::cerr << "Unknown project '" << a.id << "'. Projects:";
            for (const auto &id : ids) std::cerr << ' ' << id;
            std::cerr << std::endl;
            return 1;
        }

        const long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        int cleared = 0;
        for (const auto &key : store.keys()) {
            if (key.size() <= kSuffix.size()
                || key.compare(key.size() - kSuffix.size(), kSuffix.size(), kSuffix) != 0)
                continue;
            const std::string id = key.substr(0, key.size() - kSuffix.size());
            if (a.id != "all" && a.id != id) continue;
            const std::string value = store.getString(key);
            if (value.empty()) continue;   // already clear

            // A wait that already ended: say so and ask (--yes answers yes).
            long long until = 0;
            try { until = std::stoll(value); } catch (...) { until = 0; }
            if (until <= now) {
                const long long agoMin = until > 0 ? (now - until) / 60000 : 0;
                std::cout << id << ": the wait is already over"
                          << (until > 0 ? " (ended " + std::to_string(agoMin) + " min ago)" : "")
                          << ". Delete the record anyway? [y/N] " << std::flush;
                std::string answer;
                if (a.yes) {
                    answer = "y";
                    std::cout << "y" << std::endl;
                } else if (!std::getline(std::cin, answer)) {
                    answer = "n";
                    std::cout << std::endl;
                }
                if (answer != "y" && answer != "Y" && answer != "s" && answer != "S") {
                    std::cout << "Kept " << id << "." << std::endl;
                    continue;
                }
            }
            store.removeKey(key);
            std::cout << "Unblocked " << id << "." << std::endl;
            ++cleared;
        }
        if (cleared == 0)
            std::cout << (a.id == "all" ? "No quiz was unblocked." : "Nothing changed for " + a.id + ".") << std::endl;
        return 0;
    }
    return 0;
}

int runTranslate(const TranslateArgs &a)
{
    zowi::TranslationEngine engine;

    // Qt-aware loader: filesystem first, then the compiled-in Qt resource
    // (CLI_I18N_RC) for packaged builds with no i18n/ beside the binary.
    engine.setTranslationLoader([](const std::string &locale) {
        const QString name = QString::fromLatin1("zowi_%1.json").arg(QString::fromStdString(locale));
        const QString fs = QStringLiteral("i18n/") + name;
        QString path;
        if (QFile::exists(fs))
            path = fs;
        else
            path = QStringLiteral(":/i18n/") + name;

        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            return std::string();
        return file.readAll().toStdString();
    });

    engine.load(a.locale);
    std::string result = engine.translate(a.context, a.source);
    std::cout << result << std::endl;
    return 0;
}

// `config sources`: which layers are in effect, then each key with the layer
// that gave it its value, then the values a switched-off layer tried to set.
std::string configSourcesText(const zowi::ConfigStore &store)
{
    std::ostringstream out;
    const zowi::ConfigLayerStatus layers = store.layerStatus();
    const bool envAllowed = store.getBool("allow_environment_config");

    out << "Layers, highest priority first:" << std::endl;
    out << "  system       " << layers.systemPath << "  "
              << (layers.systemFound ? "found" : "not found") << std::endl;
    out << "  environment  ZOWI_<KEY>  "
              << (envAllowed ? "on" : "off (allow_environment_config is false)") << std::endl;
    out << "  user         " << layers.userPath << "  "
              << (!layers.userFound ? "not found" : layers.userAllowed ? "on" : "off (allow_user_config is false)")
              << std::endl;
    out << "  default      "
        << (compiledConfigSource() == "folder" ? "src/config.json (this folder)" : "built into zowi_cli")
        << std::endl;

    out << std::endl;
    const auto keys = store.keys();
    std::size_t keyWidth = 3;
    for (const auto &k : keys) keyWidth = std::max(keyWidth, k.size());
    out << std::left << std::setw(static_cast<int>(keyWidth) + 2) << "KEY"
              << std::setw(13) << "ORIGIN" << "VALUE" << std::endl;
    for (const auto &k : keys) {
        out << std::left << std::setw(static_cast<int>(keyWidth) + 2) << k
                  << std::setw(13) << zowi::ConfigStore::originName(store.originOf(k))
                  << store.get(k) << std::endl;
    }

    const auto &ignored = store.ignoredOverrides();
    if (!ignored.empty()) {
        out << std::endl << "Ignored (set by a layer that is switched off, so it has no effect):" << std::endl;
        for (const auto &item : ignored) {
            out << "  " << item.key << " = " << item.value << "  ("
                      << zowi::ConfigStore::originName(item.origin) << ")" << std::endl;
        }
    }
    return out.str();
}

int runConfig(const ConfigArgs &a)
{
    zowi::ConfigStore store = effectiveConfig();

    if (a.sources) {
        std::cout << configSourcesText(store);
        return 0;
    }
    if (a.get) {
        std::string val = store.get(a.key);
        if (val.empty()) {
            std::cerr << "Key not found: " << a.key << std::endl;
            return 1;
        }
        std::cout << val << std::endl;
    } else if (a.list) {
        for (const auto &k : store.keys()) {
            std::string val = store.get(k);
            std::cout << k << "=" << val << std::endl;
        }
    }
    return 0;
}

// `logs`: reads the daily log files of zowi_cli (ZowiCLI-DATE.log) and of the GUI
// (ZowiDesktop-DATE.log) from the log folder. Lines of both are merged by time.
int runLogs(const LogsArgs &a)
{
    const std::string day = a.day.empty() ? zowi::localDay() : a.day;
    if (!zowi::isValidDay(day)) {
        std::cerr << "Invalid day '" << day << "': use YYYY-MM-DD." << std::endl;
        return 1;
    }

    const std::string dir = zowi::logDirectory();
    const std::string cliName = zowi::logFileName("cli", day);
    const std::string guiName = zowi::logFileName("gui", day);

    if (a.path) {
        auto state = [&](const std::string &name) {
            return std::filesystem::exists(dir + "/" + name) ? std::string() : std::string("  (not created yet)");
        };
        std::cout << "Folder: " << dir << std::endl;
        std::cout << "CLI: " << cliName << state(cliName) << std::endl;
        std::cout << "GUI: " << guiName << state(guiName) << std::endl;
        return 0;
    }

    std::vector<std::string> cliLines, guiLines;
    if (a.source != "gui") cliLines = zowi::readLogLines(dir + "/" + cliName);
    if (a.source != "cli") guiLines = zowi::readLogLines(dir + "/" + guiName);
    if (cliLines.empty() && guiLines.empty()) {
        std::cout << "No log for " << day << " yet (folder: " << dir << ")." << std::endl;
        return 0;
    }

    // With both logs, each entry says where it comes from.
    const bool both = a.source == "all";
    auto lines = zowi::mergeByTimestamp(cliLines, guiLines, both ? "[cli]" : "", both ? "[gui]" : "");
    if (a.errors) lines = zowi::onlyWarningsAndErrors(lines);
    lines = zowi::lastLines(lines, static_cast<std::size_t>(a.tail));
    if (lines.empty()) {
        std::cout << "No warnings or errors for " << day << "." << std::endl;
        return 0;
    }
    for (const auto &line : lines) std::cout << line << std::endl;
    return 0;
}

#ifdef ZOWI_HAVE_SERIAL
int runPorts()
{
    auto ports = SerialBackend::listSerialPorts();
    if (ports.empty()) {
        std::cout << "No USB serial ports found (/dev/ttyUSB*, /dev/ttyACM*)." << std::endl;
    } else {
        std::cout << "Available USB serial ports:" << std::endl;
        for (const auto &p : ports) std::cout << "  " << p << std::endl;
    }
    return 0;
}
#else
int runPorts()
{
    std::cout << "USB serial ports not available on this platform." << std::endl;
    return 0;
}
#endif

// Does a discovered device pass the Zowi filters of `scan` (name, MAC prefix)?
bool isZowiCandidate(const zowi::DeviceInfo &dev, const ScanArgs &filters, const std::string &macPrefix)
{
    auto upper = [](std::string text) {
        std::transform(text.begin(), text.end(), text.begin(), ::toupper);
        return text;
    };
    const bool macMatches = upper(dev.address).find(upper(macPrefix)) == 0;
    if (filters.filterName) {
        std::string nameLower = dev.name;
        std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);
        if (nameLower.find("zowi") != std::string::npos) return true;
        return filters.filterMac && !macPrefix.empty() && macMatches;
    }
    if (filters.filterMac && !macPrefix.empty()) return macMatches;
    return true;
}

// Scans for `seconds` and returns the matching devices in the order they were first
// found, each address once (the platform repeats the devices it sees again).
// `printAsFound` prints each one as it is found (for `scan`).
std::vector<zowi::DeviceInfo> scanForZowiRobots(QCoreApplication &qtApp, int seconds,
                                                const ScanArgs &filters, bool printAsFound)
{
#ifdef ZOWI_HAVE_NATIVE_BT
    zowi::NativeBluetoothBackend bt;
#else
    zowi::QtBluetoothBackend bt;
#endif

    zowi::ConfigStore config = effectiveConfig();
    const std::string macPrefix = config.get("zowi_mac_prefix");

    std::mutex foundMutex;
    std::vector<zowi::DeviceInfo> found;

    bt.onDeviceFound([&](const zowi::DeviceInfo &dev) {
        if (!isZowiCandidate(dev, filters, macPrefix)) return;
        std::lock_guard<std::mutex> lock(foundMutex);
        for (const auto &known : found)
            if (known.address == dev.address) return;
        found.push_back(dev);
        if (printAsFound) std::cout << dev.name << " [" << dev.address << "]" << std::endl;
    });

    bt.onError([](const std::string &msg) {
        std::cerr << "Error: " << msg << std::endl;
    });

    bt.startDiscovery();

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    while (std::chrono::steady_clock::now() < deadline) {
        qtApp.processEvents();
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    bt.stopDiscovery();

    std::lock_guard<std::mutex> lock(foundMutex);
    return found;
}

int runScan(int argc, char **argv, const ScanArgs &a)
{
    QCoreApplication qtApp(argc, argv);

    std::cout << "Scanning for " << a.timeout << "s..." << std::endl;
    const auto found = scanForZowiRobots(qtApp, a.timeout, a, true);

    if (found.empty()) {
        std::cout << "No devices found." << std::endl;
    } else {
        std::cout << found.size() << " device(s) found." << std::endl;
    }
    return 0;
}

int runConnect(int argc, char **argv, const ConnectArgs &a)
{
    QCoreApplication qtApp(argc, argv);
    resetRobotState();

    std::string address = a.address;
    if (a.scan) {
        if (a.backend == "usb" || !a.tty.empty()) {
            std::cerr << "--scan works over Bluetooth: drop --backend usb and --tty, or give the address." << std::endl;
            return 1;
        }
        std::cout << "Scanning for " << ScanArgs{}.timeout << "s..." << std::endl;
        const auto found = scanForZowiRobots(qtApp, ScanArgs{}.timeout, ScanArgs{}, false);
        if (found.empty()) {
            std::cout << "No Zowi robots found." << std::endl;
            return 1;
        }
        std::cout << found.size() << " Zowi robot(s) found:" << std::endl;
        for (std::size_t i = 0; i < found.size(); ++i) {
            std::cout << "  " << (i + 1) << ". " << found[i].name << " [" << found[i].address << "]" << std::endl;
        }
        if (static_cast<std::size_t>(a.number) > found.size()) {
            std::cerr << "Only " << found.size() << " robot(s) found; -n " << a.number << " is out of range." << std::endl;
            return 1;
        }
        address = found[static_cast<std::size_t>(a.number - 1)].address;
        std::cout << "Connecting to robot " << a.number << " of " << found.size() << "..." << std::endl;
    } else if (address.empty()) {
        std::cerr << "Give the address of the robot, or use --scan to pick one from a scan." << std::endl;
        return 1;
    }

    std::string target, boundTty;
    auto bt = prepareFlashBackend(a.backend, address, a.tty, a.baud, target, boundTty);
    if (!bt) return 1;

    // Over USB the robot takes a while to boot and start emitting data, so give
    // it a longer default timeout (8s) unless the user asked for more.
#ifdef ZOWI_HAVE_SERIAL
    const bool isUsb = (dynamic_cast<SerialBackend *>(bt.get()) != nullptr);
#else
    const bool isUsb = false;
#endif
    const int effTimeout = isUsb ? std::max(a.timeout, 8) : a.timeout;

#ifndef ZOWI_HAVE_NATIVE_BT
    if (auto *qtBt = dynamic_cast<zowi::QtBluetoothBackend *>(bt.get())) {
        std::cout << "Discovering " << target << "..." << std::endl;
        discoverDevice(qtApp, *qtBt, target, kDiscoveryTimeoutMs);
    }
#endif

    std::cout << "Connecting to " << target << "..." << std::endl;

    bt->onDataReceived([](const std::string &data) {
        onDataReceived(data);
    });

    bt->onConnectionChanged([&](bool connected) {
        g_connected = connected;
        if (connected) {
            std::cout << "Connected. Waiting for robot data..." << std::endl;
        } else {
            std::cout << "\n\nDisconnected." << std::endl;
        }
    });

    bt->onError([&](const std::string &msg) {
        std::cerr << "Error: " << msg << std::endl;
    });

    bt->connect(target);

    // Poll until the robot reports its full identity (it reboots right after
    // the link opens, so the first request is often swallowed).
    waitForRobotIdentity(qtApp, *bt, (effTimeout + 2) * 1000);

    bt->disconnect();
    if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");

    std::cout << std::endl;
    if (!g_robotName.empty()) {
        std::cout << "  Name:    " << g_robotName << std::endl;
    } else {
        std::cout << "  Name:    (not received)" << std::endl;
    }
    if (!g_appId.empty()) {
        std::cout << "  App ID:  " << g_appId << std::endl;
    } else {
        std::cout << "  App ID:  (not received)" << std::endl;
    }
    if (g_battery >= 0) {
        std::cout << "  Battery: " << g_battery << "%" << std::endl;
    } else {
        std::cout << "  Battery: (not received)" << std::endl;
    }
    std::cout << "  Address: " << target << std::endl;

    zowi::SessionStore store("ZowiDesktop", "ZowiApp");
    store.setString("activeZowiDeviceAddress", target);
    store.setString("activeZowiTransport", a.backend == "usb" ? zowi::kTransportUsb : zowi::kTransportBt);
    if (!g_robotName.empty()) {
        store.setString("activeZowiName", g_robotName);
    }
    if (!g_appId.empty()) {
        store.setString("activeZowiAppId", g_appId);
    }
    if (g_battery >= 0) {
        store.setInt("activeZowiBattery", static_cast<int>(g_battery));
    }
    store.setBool("wizardDismissed", true);

    std::cout << std::endl << "Pairing saved to session." << std::endl;
    return 0;
}

int runRename(int argc, char **argv, const RenameArgs &a)
{
    // The firmware command is space-delimited and the name ends up in EEPROM:
    // only letters are accepted (no digits, spaces or symbols).
    if (a.name.size() > zowi::kMaxRobotNameBytes) {
        std::cerr << "Invalid name '" << a.name << "': at most " << zowi::kMaxRobotNameBytes
                  << " characters (the robot's memory is that small)."
                  << std::endl;
        return 1;
    }
    if (!zowi::isValidRobotName(a.name)) {
        std::cerr << "Invalid name '" << a.name
                  << "': use letters A-Z only (no accents, ñ, digits, spaces or symbols), or the start-up names # and $." << std::endl;
        return 1;
    }

    QCoreApplication qtApp(argc, argv);
    resetRobotState();

    zowi::SessionStore session("ZowiDesktop", "ZowiApp");
    std::string savedAddr = session.getString("activeZowiDeviceAddress");
    if (savedAddr.empty()) {
        std::cerr << "No paired device found. Run 'connect' first." << std::endl;
        return 1;
    }

    // Pick the backend: explicit --backend, else the transport used at connect
    // time, else Bluetooth by default.
    std::string backend = a.backend;
    if (backend == "auto") {
        backend = session.getString("activeZowiTransport");
        if (backend == "bt") backend = "bluetooth";
        if (backend.empty()) backend = "bluetooth";
    }

    std::string target, boundTty;
    auto bt = prepareFlashBackend(backend, savedAddr, a.tty, a.baud, target, boundTty);
    if (!bt) return 1;

#ifdef ZOWI_HAVE_SERIAL
    const bool isUsb = (dynamic_cast<SerialBackend *>(bt.get()) != nullptr);
#else
    const bool isUsb = false;
#endif
    const int effTimeout = isUsb ? std::max(a.timeout, 8) : a.timeout;

#ifndef ZOWI_HAVE_NATIVE_BT
    if (auto *qtBt = dynamic_cast<zowi::QtBluetoothBackend *>(bt.get())) {
        std::cout << "Discovering " << target << "..." << std::endl;
        discoverDevice(qtApp, *qtBt, target, kDiscoveryTimeoutMs);
    }
#endif

    std::cout << "Connecting to " << target << "..." << std::endl;

    bt->onConnectionChanged([](bool connected) {
        g_connected = connected;
    });

    bt->onDataReceived([](const std::string &data) {
        onDataReceived(data);
    });

    bt->onError([&](const std::string &msg) {
        std::cerr << "Error: " << msg << std::endl;
    });

    bt->connect(target);

    if (!waitUntil(qtApp, effTimeout * 1000, []() {
            std::lock_guard<std::mutex> lock(g_mtx);
            return g_connected;
        })) {
        std::cerr << "Could not connect to the robot within " << effTimeout << "s." << std::endl;
        bt->disconnect();
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 1;
    }

    // The robot resets and plays its connection animation right after the
    // link opens; a rename sent during that window is swallowed. Wait until
    // it answers a request before sending (same readiness gate as
    // connect/status/the one-shot commands).
    if (!waitForRobotReady(qtApp, *bt, (effTimeout + 2) * 1000)) {
        std::cerr << "Robot not ready (still booting?). Rename not sent." << std::endl;
        bt->disconnect();
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 1;
    }
    if (!usbIdentityOk(qtApp, *bt, isUsb, (effTimeout + 2) * 1000)) {
        bt->disconnect();
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 1;
    }

    std::cout << "Connected. Sending rename command..." << std::endl;
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        g_finalAck = false;
    }
    const std::string cmd = zowi::makeCommand(zowi::Command::SetName, a.name);
    if (g_debugLog) {
        std::cout << "robot tx: R " << a.name << std::endl;
    }
    bt->send(cmd);

    // Over USB the robot often does not ACK the rename (no &&F), so the ack
    // wait is best-effort; the warning below covers the silent case. The
    // window keeps the command's original effTimeout + 2 budget (the EEPROM
    // write makes the firmware slow to answer).
    const bool renamed = waitUntil(qtApp, (effTimeout + 2) * 1000, []() {
        std::lock_guard<std::mutex> lock(g_mtx);
        return g_finalAck;
    });

    if (!renamed) {
        std::cerr << "Warning: the robot did not acknowledge the rename; the new name may not have been saved." << std::endl;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    bt->disconnect();
    if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");

    session.setString("activeZowiName", a.name);
    std::cout << "Robot renamed to '" << a.name << "'." << std::endl;
    std::cout << "Session updated." << std::endl;
    return 0;
}

// Shared implementation for restore / alarm / adivinawi. Prepares the backend,
// connects, installs the firmware and releases any bound RFCOMM TTY.
int runFirmware(int argc, char **argv, const FirmwareArgs &a, const std::string &actionLabel)
{
    // The firmware file: the one given, or the bundled one (from this folder or built in).
    std::string tempCopy;
    const std::string firmwarePath = firmwareFileFor(a.firmwarePath, tempCopy);
    if (firmwarePath.empty()) {
        std::cerr << "Error: firmware file not found: " << a.firmwarePath << std::endl;
        return 1;
    }
    struct RemoveTempCopy {
        std::string path;
        ~RemoveTempCopy() { std::error_code ec; if (!path.empty()) std::filesystem::remove(path, ec); }
    } removeTempCopy{tempCopy};
    if (!tempCopy.empty())
        std::cout << "Using the firmware built into zowi_cli ("
                  << std::filesystem::path(a.firmwarePath).filename().string() << ")." << std::endl;

    QCoreApplication qtApp(argc, argv);
    zowi::SessionStore session("ZowiDesktop", "ZowiApp");
    zowi::FirmwareInstaller installer;
    std::string connectTarget, boundTty;
    // Resolve backend the same way as other commands: explicit --backend wins;
    // with --backend auto, use the transport registered in session.
    std::string backend = a.backend;
    if (backend == "auto") {
        backend = session.getString("activeZowiTransport");
        if (backend == "bt") backend = "bluetooth";
        if (backend.empty()) backend = "bluetooth";
    }
    const std::string addr = a.address.empty()
                                 ? session.getString("activeZowiDeviceAddress")
                                 : a.address;
    auto bt = prepareFlashBackend(backend, addr, a.tty, a.baud, connectTarget, boundTty);
    if (!bt) return 1;
    // Firmware flashing drives the bootloader explicitly via pulseReset(); do
    // not add the control-connection boot delay.
#ifdef ZOWI_HAVE_SERIAL
    if (auto *serial = dynamic_cast<SerialBackend *>(bt.get()))
        serial->setBootDelayMs(0);
#endif
#ifndef ZOWI_HAVE_NATIVE_BT
    if (auto *qtBt = dynamic_cast<zowi::QtBluetoothBackend *>(bt.get())) {
        std::cout << "Discovering " << connectTarget << "..." << std::endl;
        discoverDevice(qtApp, *qtBt, connectTarget, kDiscoveryTimeoutMs);
    }
#endif
    bt->setAutoReconnect(true, 100);
    bt->onDataReceived([&](const std::string &d) {
        if (installer.isEnabled()) {
            installer.feed(d);
        } else {
            onDataReceived(d);
        }
    });
    bt->onConnectionChanged([](bool c) {
        g_connected = c;
        if (c) g_connectedOnce = true;
        std::cout << (c ? "Connection open." : "Disconnected.") << std::endl;
    });
    bt->onError([](const std::string &m) { std::cerr << "Error: " << m << std::endl; });
    if (!bt->connect(connectTarget)) {
        std::cerr << "Failed to connect: " << bt->lastError() << std::endl;
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 1;
    }
    // Pulse DTR AFTER the port is open to force the MCU into the bootloader.
    // The implicit auto-reset on (re)open is not reliable (DTR is usually
    // already high from the previous session, so there is no edge through
    // the coupling capacitor).  A fresh reset right before the sync
    // maximises the bootloader window.  Same approach as the GUI.
#ifdef ZOWI_HAVE_SERIAL
    if (auto *serial = dynamic_cast<SerialBackend *>(bt.get()))
        serial->pulseReset();
#endif
    const bool ok = installFirmwareToPairedZowi(qtApp,
                                                *bt,
                                                session,
                                                installer,
                                                actionLabel,
                                                firmwarePath,
                                                a.batteryTimeout,
                                                a.timeout,
                                                a.forceLowBattery,
                                                a.protocol);
    if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
    return ok ? 0 : 1;
}

int runDisconnect(int argc, char **argv)
{
    zowi::SessionStore store("ZowiDesktop", "ZowiApp");

    std::string savedName = store.getString("activeZowiName");
    std::string savedAddr = store.getString("activeZowiDeviceAddress");

    if (!savedAddr.empty()) {
        std::string label = savedName.empty() ? "(unknown)" : savedName;
        std::cout << "Disconnecting from " << label
                  << " [" << savedAddr << "]..." << std::endl;

        QCoreApplication qtApp(argc, argv);
#ifdef ZOWI_HAVE_NATIVE_BT
        zowi::NativeBluetoothBackend bt;
#else
        zowi::QtBluetoothBackend bt;
#endif

        bool unpairOk = false;
        std::string unpairMsg;
        QEventLoop loop;
        QTimer timer;
        timer.setSingleShot(true);
        bt.onUnpairResult([&](bool ok, const std::string &msg) {
            unpairOk = ok;
            unpairMsg = msg;
            loop.quit();
        });
        QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
        timer.start(5000);
        bt.unpair(savedAddr);
        loop.exec();

        if (timer.isActive()) timer.stop();
        if (unpairOk) {
            std::cout << "  Bluetooth device removed from system." << std::endl;
        } else {
            std::cout << "  Warning: could not remove Bluetooth device"
                      << (!unpairMsg.empty() ? ": " + unpairMsg : "")
                      << std::endl;
        }

        std::cout << "  Pairing data cleared." << std::endl;
    } else {
        std::cout << "No device was paired." << std::endl;
    }

    store.setString("activeZowiDeviceAddress", "");
    store.setString("activeZowiName", "");
    store.setBool("wizardDismissed", false);
    return 0;
}

int runStatus(int argc, char **argv, const StatusArgs &a)
{
    zowi::SessionStore store("ZowiDesktop", "ZowiApp");

    std::string addr = store.getString("activeZowiDeviceAddress");
    std::string name = store.getString("activeZowiName");
    std::string appId = store.getString("activeZowiAppId");
    int battery = store.getInt("activeZowiBattery", -1);
    bool dismissed = store.getBool("wizardDismissed", false);

    if (addr.empty()) {
        std::cout << "No Zowi connected." << std::endl;
        return 0;
    }

    // Resolve the backend: explicit --backend, else the transport used at
    // connect time, else Bluetooth by default.
    std::string backend = a.backend;
    if (backend == "auto") {
        backend = store.getString("activeZowiTransport");
        if (backend == "bt") backend = "bluetooth";
        if (backend.empty()) backend = "bluetooth";
    }

    // Attempt a live connection so the reported state reflects the robot's
    // actual running firmware rather than the (possibly stale) session cache.
    // Use the registered transport (USB or Bluetooth); the address saved for
    // USB is the TTY path, which is what the serial backend expects.
    bool live = false;
    bool btAvailable = false, usbAvailable = false;   // which transport could be opened (for the situation)
    {
        QCoreApplication qtApp(argc, argv);
        resetRobotState();

        std::string target, boundTty;
        auto bt = prepareFlashBackend(backend, addr, a.tty, a.baud, target, boundTty);
        if (bt) {
#ifdef ZOWI_HAVE_SERIAL
            const bool openedUsb = (dynamic_cast<SerialBackend *>(bt.get()) != nullptr);
#else
            const bool openedUsb = false;
#endif
            if (openedUsb) usbAvailable = true;
            else btAvailable = true;
        }
        if (!bt) {
            std::cout << "Could not open a backend for '" << addr << "'; showing last known (cached) state." << std::endl;
        } else {
        #ifdef ZOWI_HAVE_SERIAL
    const bool isUsb = (dynamic_cast<SerialBackend *>(bt.get()) != nullptr);
#else
    const bool isUsb = false;
#endif
            const int effTimeout = isUsb ? std::max(a.timeout, 8) : a.timeout;
#ifndef _WIN32
            if (auto *qtBt = dynamic_cast<zowi::QtBluetoothBackend *>(bt.get())) {
                std::cout << "Discovering " << target << "..." << std::endl;
                discoverDevice(qtApp, *qtBt, target, kDiscoveryTimeoutMs);
            }
#endif

            bt->onDataReceived([](const std::string &data) { onDataReceived(data); });
            bt->onConnectionChanged([](bool connected) {
                if (connected) std::cout << "Connected. Reading live status..." << std::endl;
            });
            bt->onError([](const std::string &msg) { std::cerr << "Error: " << msg << std::endl; });

            std::cout << "Connecting to " << target << "..." << std::endl;
            bt->connect(target);
            if (waitForRobotIdentity(qtApp, *bt, (effTimeout + 2) * 1000)) {
                live = true;
                if (!g_robotName.empty()) name = g_robotName;
                if (!g_appId.empty()) appId = g_appId;
                if (g_battery >= 0) battery = static_cast<int>(g_battery);

                store.setString("activeZowiName", name);
                store.setString("activeZowiAppId", appId);
                store.setInt("activeZowiBattery", battery);
            }
            bt->disconnect();
            if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        }
    }

    if (!live) {
        std::cout << "Could not reach the robot; showing last known (cached) state." << std::endl;
    }

    std::cout << "Zowi connected:" << std::endl;
    std::cout << "  Name:    " << (name.empty() ? "(unknown)" : name) << std::endl;
    std::cout << "  Address: " << addr << std::endl;
    std::cout << "  App ID:  " << (appId.empty() ? "(unknown)" : appId)
              << (live ? "" : "  (cached)") << std::endl;
    std::cout << "  Battery: " << (battery >= 0 ? std::to_string(battery) + "%" : "(unknown)")
              << (live ? "" : "  (cached)") << std::endl;
    std::cout << "  Wizard:  " << (dismissed ? "completed" : "not completed") << std::endl;

    // Where the connection stands, from the same rules the app uses.
    const zowi::TransportKind registered = zowi::transportFromString(store.getString("activeZowiTransport"));
    zowi::SituationInputs facts;
    facts.registered = true;
    facts.registeredTransport = registered;
    facts.bluetoothAvailable = btAvailable;
    facts.usbAvailable = usbAvailable;
    facts.connected = live;
    const zowi::Situation situation = zowi::computeSituation(facts);
    const char *transportName = registered == zowi::TransportKind::Usb ? "USB"
                              : registered == zowi::TransportKind::Bluetooth ? "Bluetooth"
                              : "(unknown)";
    std::cout << "  Transport: " << transportName << std::endl;
    std::cout << "  Situation: " << zowi::situationName(situation)
              << " (" << zowi::situationDescription(situation) << ")" << std::endl;
    const long long ageMs = millisSinceLastRobotData();
    if (ageMs < 0) {
        std::cout << "  Last data: none in this run" << std::endl;
    } else {
        std::ostringstream age;
        age << std::fixed << std::setprecision(1) << ageMs / 1000.0 << " s ago";
        std::cout << "  Last data: " << age.str() << std::endl;
    }
    return 0;
}

// Builds the protocol string for a firmware MoveID (1-20) at the given speed.
// Shared by the move one-shot and the control keybindings; sizes use each
// builder's default, matching the GUI pad.
bool buildMoveIdCommand(int id, zowi::MovementSpeed spd, std::string &cmd) {
    switch (id) {
        case 1:  cmd = zowi::commandWalkForward(spd); return true;
        case 2:  cmd = zowi::commandWalkBackward(spd); return true;
        case 3:  cmd = zowi::commandTurnLeft(spd); return true;
        case 4:  cmd = zowi::commandTurnRight(spd); return true;
        case 5:  cmd = zowi::commandUpDown(spd); return true;
        case 6:  cmd = zowi::commandMoonwalkerLeft(spd); return true;
        case 7:  cmd = zowi::commandMoonwalkerRight(spd); return true;
        case 8:  cmd = zowi::commandSwing(spd); return true;
        case 9:  cmd = zowi::commandCrusaitoForward(spd); return true;
        case 10: cmd = zowi::commandCrusaitoBackward(spd); return true;
        case 11: cmd = zowi::commandJump(spd); return true;
        case 12: cmd = zowi::commandFlappingLeft(spd); return true;
        case 13: cmd = zowi::commandFlappingRight(spd); return true;
        case 14: cmd = zowi::commandTiptoeSwing(spd); return true;
        case 15: cmd = zowi::commandBendForward(spd); return true;
        case 16: cmd = zowi::commandBendBackward(spd); return true;
        case 17: cmd = zowi::commandShakeLegLeft(spd); return true;
        case 18: cmd = zowi::commandShakeLegRight(spd); return true;
        case 19: cmd = zowi::commandJitter(spd); return true;
        case 20: cmd = zowi::commandAscendingTurn(spd); return true;
        default: return false;
    }
}

int runControl(int argc, char **argv, const ControlArgs &a)
{
    QCoreApplication qtApp(argc, argv);
    resetRobotState();

    zowi::SessionStore session("ZowiDesktop", "ZowiApp");

    std::string backend = a.backend;
    if (backend == "auto") {
        backend = session.getString("activeZowiTransport");
        if (backend == "bt") backend = "bluetooth";
        if (backend.empty()) backend = "bluetooth";
    }

    const std::string ctrlAddr = a.address.empty()
                                     ? session.getString("activeZowiDeviceAddress")
                                     : a.address;
    if (ctrlAddr.empty()) {
        std::cerr << "No paired device found. Run 'connect' first or pass --address." << std::endl;
        return 1;
    }

    std::string target, boundTty;
    auto bt = prepareFlashBackend(backend, ctrlAddr, a.tty, a.baud, target, boundTty);
    if (!bt) return 1;

#ifdef ZOWI_HAVE_SERIAL
    const bool isUsb = (dynamic_cast<SerialBackend *>(bt.get()) != nullptr);
#else
    const bool isUsb = false;
#endif
    const int effTimeout = isUsb ? std::max(a.timeout, 8) : a.timeout;

    // Speed as an index: 0=slow, 1=medium, 2=fast (matches the original app's
    // speedArray = {2000, 1000, 700}).
    int speedIndex = 1;  // default medium
    if (a.speed == "slow") speedIndex = 0;
    else if (a.speed == "fast") speedIndex = 2;
    else if (a.speed != "medium") {
        std::cerr << "Unknown speed '" << a.speed << "'; using 'medium'.\n";
    }
    auto speedFromIndex = [](int idx) -> zowi::MovementSpeed {
        switch (idx) {
            case 0: return zowi::MovementSpeed::Slow;
            case 2: return zowi::MovementSpeed::Fast;
            default: return zowi::MovementSpeed::Medium;
        }
    };
    auto speedNameFromIndex = [](int idx) -> const char* {
        switch (idx) {
            case 0: return "SLOW";
            case 2: return "FAST";
            default: return "MEDIUM";
        }
    };
    zowi::MovementSpeed speed = speedFromIndex(speedIndex);

#ifndef ZOWI_HAVE_NATIVE_BT
    if (auto *qtBt = dynamic_cast<zowi::QtBluetoothBackend *>(bt.get())) {
        std::cout << "Discovering " << target << "..." << std::endl;
        discoverDevice(qtApp, *qtBt, target, kDiscoveryTimeoutMs);
    }
#endif

    std::cout << "Connecting to " << target << "..." << std::endl;

    bt->onDataReceived([](const std::string &data) { onDataReceived(data); });
    bt->onConnectionChanged([&](bool connected) {
        g_connected = connected;
        if (connected) {
            std::cout << "Connected. Drive with the arrow keys (ESC or 'q' to quit)." << std::endl;
        } else {
            std::cout << "\n\nDisconnected." << std::endl;
        }
    });
    bt->onError([&](const std::string &msg) { std::cerr << "Error: " << msg << std::endl; });

    bt->connect(target);

    if (!waitUntil(qtApp, effTimeout * 1000, []() {
            std::lock_guard<std::mutex> lock(g_mtx);
            return g_connected;
        })) {
        std::cerr << "Could not connect to the robot within " << effTimeout << "s." << std::endl;
        bt->disconnect();
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 1;
    }

    if (!usbIdentityOk(qtApp, *bt, isUsb, (effTimeout + 2) * 1000)) {
        bt->disconnect();
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 1;
    }

    if (waitForBatteryLevel(qtApp, 2000) && g_battery >= 0 && g_battery < lowBatteryThreshold()) {
        std::cout << "Warning: battery is low (" << g_battery << "%). Consider recharging.\n";
    }

    const bool interactive = isatty(g_stdinFd) && enableRawMode();
    if (interactive) {
        std::atexit(disableRawMode);
        std::signal(SIGINT, [](int) {
            g_quit.store(true);
            disableRawMode();
        });
    } else {
        std::cout << "Interactive control requires a terminal; cannot read arrow keys.\n";
        bt->send(zowi::commandStop());
        bt->disconnect();
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 0;
    }

    std::cout << "Controls:\n"
                 "  Drive (hold): UP/W forward   DOWN/S backward   LEFT/A moonwalker-L\n"
                 "                RIGHT/D moonwalker-R   Q turn-L   E turn-R\n"
                 "  Actions (hold): j jump  u updown  v swing  t tiptoe-swing\n"
                 "                f flapping-L  r flapping-R  b bend-F  g bend-B\n"
                 "                k shake-leg-L  o shake-leg-R  1 crusaito-F  2 crusaito-B\n"
                 "                z jitter  3 ascending-turn\n"
                 "  +/- speed   ESC/Ctrl+C quit\n";

    using clock = std::chrono::steady_clock;
    auto lastMove = clock::time_point{};  // epoch: no movement yet
    constexpr auto moveDuration = std::chrono::seconds(1);
    std::string lastKeyDisplay;
    std::string lastAction;

    while (!g_quit.load()) {
        {
            std::lock_guard<std::mutex> lock(g_mtx);
            if (!g_connected) break;
        }
        qtApp.processEvents();

        std::string key = readKey();
        if (!key.empty()) {
            if (key == "quit") {
                g_quit.store(true);
                break;
            }
            if (key == "speed_up" || key == "speed_down") {
                if (key == "speed_up" && speedIndex < 2) speedIndex++;
                if (key == "speed_down" && speedIndex > 0) speedIndex--;
                speed = speedFromIndex(speedIndex);
                lastKeyDisplay = (key == "speed_up") ? "+" : "-";
                lastAction = std::string("speed ") + speedNameFromIndex(speedIndex);
                std::cout << "\x1b[2K\r[SPEED: " << speedNameFromIndex(speedIndex) << "]" << std::flush;
                continue;
            }
            std::string cmd;
            std::string action;
            if (key == "up") { cmd = zowi::commandWalkForward(speed); action = "forward"; }
            else if (key == "down") { cmd = zowi::commandWalkBackward(speed); action = "backward"; }
            else if (key == "left") { cmd = zowi::commandMoonwalkerLeft(speed); action = "moonwalker left"; }
            else if (key == "right") { cmd = zowi::commandMoonwalkerRight(speed); action = "moonwalker right"; }
            else if (key == "turn_left") { cmd = zowi::commandTurnLeft(speed); action = "turn left"; }
            else if (key == "turn_right") { cmd = zowi::commandTurnRight(speed); action = "turn right"; }
            else if (key.compare(0, 5, "move_") == 0) {
                // Mnemonic/numeric action keys map straight to a firmware
                // MoveID via the shared builder used by the move one-shot.
                const int id = std::atoi(key.c_str() + 5);
                if (buildMoveIdCommand(id, speed, cmd)) {
                    static const char *kMoveActionNames[21] = {
                        "", "forward", "backward", "turn left", "turn right",
                        "updown", "moonwalker left", "moonwalker right", "swing",
                        "crusaito forward", "crusaito backward", "jump",
                        "flapping left", "flapping right", "tiptoe-swing",
                        "bend forward", "bend backward", "shake leg left",
                        "shake leg right", "jitter", "ascending turn"
                    };
                    action = (id >= 1 && id <= 20) ? kMoveActionNames[id] : "";
                }
            }

            if (!cmd.empty()) {
                bt->send(cmd);
                lastMove = clock::now();
                std::string keyDisplay;
                const bool isMoveKey = key.compare(0, 5, "move_") == 0;
                if (isMoveKey) {
                    keyDisplay = "M" + std::to_string(std::atoi(key.c_str() + 5));
                } else {
                    keyDisplay = key;
                    std::transform(keyDisplay.begin(), keyDisplay.end(),
                                   keyDisplay.begin(), ::toupper);
                }
                lastKeyDisplay = keyDisplay;
                lastAction = action;
                std::cout << "\x1b[2K\r[" << keyDisplay << "] " << action << std::flush;
            }
        } else if (lastMove.time_since_epoch().count() != 0
                   && clock::now() - lastMove >= moveDuration) {
            bt->send(zowi::commandStop());
            lastMove = {};  // reset so we only send stop once
            std::cout << "\x1b[2K\rStatus: idle. Speed: " << speedNameFromIndex(speedIndex)
                      << ". Last key: " << (lastKeyDisplay.empty() ? "none" : lastKeyDisplay)
                      << " (" << (lastAction.empty() ? "none" : lastAction) << ")" << std::flush;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }

    bt->send(zowi::commandStop());
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    disableRawMode();
    bt->disconnect();
    if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
    std::cout << "\n\nStopped. Disconnected. Bye!\n";
    return 0;
}

// Interactive or one-shot servo-trim calibration (protocol commands C/G).
// Interactive mode walks WARNING → LEGS → FEET → CHECK like the Android app,
// sending live G commands so the user sees each change on the robot. Trims are
// clamped to ±30°. Direct mode (all four trims given via --yl/--yr/--rl/--rr)
// persists them with a single C command.
int runCalibrate(int argc, char **argv, const CalibrateArgs &a)
{
    // Shared calibration domain model (clamps, commands, debounce policy).
    zowi::CalibrationSession calibration;

    QCoreApplication qtApp(argc, argv);
    resetRobotState();

    zowi::SessionStore session("ZowiDesktop", "ZowiApp");

    std::string backend = a.backend;
    if (backend == "auto") {
        backend = session.getString("activeZowiTransport");
        if (backend == "bt") backend = "bluetooth";
        if (backend.empty()) backend = "bluetooth";
    }

    const std::string targetAddr = a.address.empty()
                                       ? session.getString("activeZowiDeviceAddress")
                                       : a.address;
    if (targetAddr.empty()) {
        std::cerr << "No paired device found. Run 'connect' first or pass --address." << std::endl;
        return 1;
    }

    std::string target, boundTty;
    auto bt = prepareFlashBackend(backend, targetAddr, a.tty, a.baud, target, boundTty);
    if (!bt) return 1;

#ifdef ZOWI_HAVE_SERIAL
    const bool isUsb = (dynamic_cast<SerialBackend *>(bt.get()) != nullptr);
#else
    const bool isUsb = false;
#endif
    const int effTimeout = isUsb ? std::max(a.timeout, 8) : a.timeout;

#ifndef ZOWI_HAVE_NATIVE_BT
    if (auto *qtBt = dynamic_cast<zowi::QtBluetoothBackend *>(bt.get())) {
        std::cout << "Discovering " << target << "..." << std::endl;
        discoverDevice(qtApp, *qtBt, target, kDiscoveryTimeoutMs);
    }
#endif

    std::cout << "Connecting to " << target << "..." << std::endl;

    bt->onDataReceived([](const std::string &data) { onDataReceived(data); });
    bt->onConnectionChanged([&](bool connected) {
        g_connected = connected;
        if (connected) {
            std::cout << "Connected." << std::endl;
        } else {
            std::cout << "\n\nDisconnected." << std::endl;
        }
    });
    bt->onError([&](const std::string &msg) { std::cerr << "Error: " << msg << std::endl; });

    bt->connect(target);

    if (!waitUntil(qtApp, effTimeout * 1000, []() {
            std::lock_guard<std::mutex> lock(g_mtx);
            return g_connected;
        })) {
        std::cerr << "Could not connect to the robot within " << effTimeout << "s." << std::endl;
        bt->disconnect();
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 1;
    }

    if (!usbIdentityOk(qtApp, *bt, isUsb, (effTimeout + 2) * 1000)) {
        bt->disconnect();
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 1;
    }

    const bool lowBattery = waitForBatteryLevel(qtApp, 2000)
                            && g_battery >= 0 && g_battery < lowBatteryThreshold();

    // Persist trims with a C command and wait for the EEPROM final ack (&&F).
    auto persistTrims = [&](const std::array<int, 4> &t) -> bool {
        {
            std::lock_guard<std::mutex> lock(g_mtx);
            g_finalAck = false;
        }
        bt->send(zowi::commandSetTrims(t[0], t[1], t[2], t[3]));
        return waitUntil(qtApp, effTimeout * 1000, []() {
            std::lock_guard<std::mutex> lock(g_mtx);
            return g_finalAck;
        });
    };

    // Move the four servos to 90 + trim in real time (volatile G command).
    auto sendServos = [&]() {
        bt->send(calibration.servosCommand());
    };

    // VICTORY gesture (firmware gesture id 12) unless --no-victory.
    auto playVictory = [&]() {
        if (!a.noVictory) {
            bt->send(zowi::commandGesture(12));
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    };

    // Start from zero trims in the firmware too. The firmware adds its stored
    // trims to every G position, so with old trims left in place the pose seen
    // while calibrating would not be the one the new trims produce.
    auto resetCalibration = [&]() {
        calibration.reset();
        persistTrims({{0, 0, 0, 0}});
        sendServos();  // show the uncalibrated neutral pose right away
        std::this_thread::sleep_for(
            std::chrono::milliseconds(zowi::CalibrationSession::kDebounceMs));
    };

    // ── Direct mode: --yl --yr --rl --rr given, no wizard ─────────
    if (a.direct) {
        const std::array<int, 4> in{{a.yl, a.yr, a.rl, a.rr}};
        const std::array<const char *, 4> names{{"YL", "YR", "RL", "RR"}};
        std::array<int, 4> trims{{0, 0, 0, 0}};
        for (size_t i = 0; i < in.size(); ++i) {
            const int clamped = calibration.clamp(in[i]);
            if (clamped != in[i]) {
                std::cout << "Warning: " << names[i] << " trim " << in[i]
                          << " clamped to " << clamped << " (range "
                          << zowi::CalibrationSession::kMinTrim << ".."
                          << zowi::CalibrationSession::kMaxTrim << ").\n";
            }
            trims[i] = clamped;
        }

        std::cout << "Setting trims: YL=" << trims[0] << " YR=" << trims[1]
                  << " RL=" << trims[2] << " RR=" << trims[3] << "\n";

        if (lowBattery) {
            std::cout << "Warning: battery is low (" << g_battery << "%). Consider recharging.\n";
        }

        if (persistTrims(trims)) {
            std::cout << "Trims saved to EEPROM.\n";
        } else {
            std::cerr << "Warning: the robot did not acknowledge the trim save; the trims may not have been persisted.\n";
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        playVictory();

        bt->disconnect();
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 0;
    }

    // ── Interactive wizard ─────────────────────────────────────
    const bool interactive = isatty(g_stdinFd) && enableRawMode();
    if (!interactive) {
        std::cerr << "Calibration requires a terminal. Pass the four trims (--yl --yr --rl --rr) for non-interactive use.\n";
        bt->disconnect();
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 1;
    }
    std::atexit(disableRawMode);
    std::signal(SIGINT, [](int) {
        g_quit.store(true);
        disableRawMode();
    });

    const int kDebounceMs = zowi::CalibrationSession::kDebounceMs;

    using clock = std::chrono::steady_clock;
    int selection = 0;  // index into trims, within the current step's pair
    long long lastServoSendMs = 0;
    bool needSend = false;
    bool finished = false;
    int result = 0;

    // Send G if the debounce allows; otherwise flag a pending flush.
    auto trySendServos = [&](bool force) {
        const long long now = force
                                 ? lastServoSendMs + kDebounceMs + 1
                                 : std::chrono::duration_cast<std::chrono::milliseconds>(
                                       clock::now().time_since_epoch()).count();
        if (calibration.shouldSend(now, lastServoSendMs)) {
            sendServos();
            needSend = false;
        } else {
            needSend = true;
        }
    };

    // Full-screen repaint of the current step.
    auto render = [&]() {
        const int step = calibration.stepIndex();
        std::cout << "\x1b[2J\x1b[H";
        std::cout << "Zowi Calibration — " << target << "\n";
        std::cout << "  YL=" << calibration.trim(0) << "  YR=" << calibration.trim(1)
                  << "  RL=" << calibration.trim(2) << "  RR=" << calibration.trim(3) << "\n";
        std::cout << "  range: " << zowi::CalibrationSession::kMinTrim << ".."
                  << zowi::CalibrationSession::kMaxTrim << " deg\n";
        std::cout << "----------------------------------------------\n";

        switch (step) {
            case 0:
                std::cout << "\nThis will move Zowi's servos to their neutral position\n"
                             "and let you adjust the four trim offsets. Trims are\n"
                             "saved permanently to the robot's EEPROM.\n";
                if (lowBattery) {
                    std::cout << "\nNOTE: battery is low (" << g_battery
                              << "%). Consider recharging.\n";
                }
                std::cout << "\n[y] Continue   [x] Cancel\n";
                break;
            case 1:
                std::cout << "\nStep 1/3 — Legs. Selected servo: "
                          << (selection == 0 ? "YL (left)" : "YR (right)") << "\n\n"
                          << "  <- / a  select left    -> / d  select right\n"
                          << "  up      +10            down    -10\n"
                          << "  +       +1             -       -1\n\n"
                          << "  [n] Next step (feet)   [x] Cancel\n";
                break;
            case 2:
                std::cout << "\nStep 2/3 — Feet. Selected servo: "
                          << (selection == 2 ? "RL (left)" : "RR (right)") << "\n\n"
                          << "  <- / a  select left    -> / d  select right\n"
                          << "  up      +10            down    -10\n"
                          << "  +       +1             -       -1\n\n"
                          << "  [n] Next step (check)  [x] Cancel\n";
                break;
            case 3:
                std::cout << "\nStep 3/3 — Check.\n\n"
                          << "  [t] Test movement (save trims + victory)\n"
                          << "  [r] Restart (reset trims to 0)\n"
                          << "  [c] Confirm and save to EEPROM\n"
                          << "  [x] Cancel\n";
                break;
        }
        std::cout << std::flush;
    };

    auto warningContinue = [&]() {
        resetCalibration();
        calibration.reset();
        std::this_thread::sleep_for(std::chrono::milliseconds(kDebounceMs));
        calibration.nextStep();
        selection = 0;
        lastServoSendMs = 0;
        needSend = false;
        render();
    };

    render();

    while (!g_quit.load() && !finished) {
        {
            std::lock_guard<std::mutex> lock(g_mtx);
            if (!g_connected) break;
        }
        qtApp.processEvents();

        if (needSend) trySendServos(false);

        std::string key = readCalibrationKey();
        if (key.empty()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
            continue;
        }

        bool changed = false;
        const int step = calibration.stepIndex();
        switch (step) {
            case 0:
                if (key == "yes") {
                    warningContinue();
                    changed = true;
                } else if (key == "quit") {
                    finished = true;
                    result = 0;
                    bt->send(zowi::commandStop());
                    std::cout << "\n\nCalibration cancelled. Trims saved by an earlier test stay on the robot.\n";
                }
                break;

            case 1:
            case 2: {
                const int lo = (step == 1) ? 0 : 2;
                const int hi = lo + 1;

                if (key == "select_left") {
                    selection = (selection == lo) ? hi : lo;
                    changed = true;
                } else if (key == "select_right") {
                    selection = (selection == hi) ? lo : hi;
                    changed = true;
                } else {
                    int delta = 0;
                    if (key == "coarse_up") delta = 10;
                    else if (key == "coarse_down") delta = -10;
                    else if (key == "fine_up") delta = 1;
                    else if (key == "fine_down") delta = -1;
                    if (delta != 0) {
                        if (calibration.adjust(selection, delta)) {
                            changed = true;
                            trySendServos(false);  // live move: G 90+trim
                        }
                    } else if (key == "next") {
                        calibration.nextStep();
                        selection = (calibration.stepIndex() == 2) ? 2 : 0;
                        changed = true;
                    } else if (key == "quit") {
                        finished = true;
                        result = 0;
                        bt->send(zowi::commandStop());
                    std::cout << "\n\nCalibration cancelled. Trims saved by an earlier test stay on the robot.\n";
                    }
                }
                break;
            }

            case 3:
                if (key == "test" || key == "confirm") {
                    const std::array<int, 4> trims{{
                        calibration.trim(0), calibration.trim(1),
                        calibration.trim(2), calibration.trim(3)}};
                    if (persistTrims(trims)) {
                        std::cout << "\nTrims saved to EEPROM.\n";
                    } else {
                        std::cerr << "\nWarning: the robot did not acknowledge the trim save; the trims may not have been persisted.\n";
                    }
                    playVictory();
                    if (key == "test") {
                        // Back to the live calibration pose so the user can
                        // keep adjusting.
                        sendServos();
                        render();
                    } else {
                        finished = true;
                        result = 0;
                        std::cout << "\n\nCalibration saved. Bye!\n";
                    }
                } else if (key == "restart") {
                    resetCalibration();
                    calibration.reset();
                    selection = 0;
                    lastServoSendMs = 0;
                    needSend = false;
                    render();
                } else if (key == "quit") {
                    finished = true;
                    result = 0;
                    bt->send(zowi::commandStop());
                    std::cout << "\n\nCalibration cancelled. Trims saved by an earlier test stay on the robot.\n";
                }
                break;
        }

        if (changed && !finished) render();
    }

    disableRawMode();
    bt->disconnect();
    if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
    return result;
}

// ── Helper: list available options for move/gesture/mouth/sing ──────────────
namespace {

void listMovements() {
    std::cout << "Available movements (case-insensitive: name, 2-letter alias or MoveID):\n";
    std::cout << "  Directional:\n";
    std::cout << "    1: forward (fw)            2: backward (bk)\n";
    std::cout << "    3: left/turn-left (lf)     4: right/turn-right (rg)\n";
    std::cout << "  Dances & gaits:\n";
    std::cout << "    6: moonwalker-left (ml)    7: moonwalker-right (mr)\n";
    std::cout << "    9: crusaito-forward (cf)  10: crusaito-backward (cb)\n";
    std::cout << "   12: flapping-left (fl)     13: flapping-right (fr)\n";
    std::cout << "   20: ascending-turn (at)\n";
    std::cout << "  Amplitude & actions:\n";
    std::cout << "    5: updown (ud)             8: swing (sw)\n";
    std::cout << "   11: jump (jp)              14: tiptoe-swing (ts)\n";
    std::cout << "   15: bend-forward (bf)      16: bend-backward (bb)\n";
    std::cout << "   17: shake-leg-left (sl)    18: shake-leg-right (sr)\n";
    std::cout << "   19: jitter (jt)\n";
    std::cout << "Usage: move <dir> [cycles] [speed]\n";
    std::cout << "  cycles: gait cycles to run (>= 1, default 1)\n";
    std::cout << "  speed:  slow (s), medium (m, default), fast (f)\n";
    std::cout << "The robot stops automatically after the requested cycles.\n";
    std::cout << "MoveID 0 is the home pose; use the stop command instead.\n";
}

void listGestures() {
    std::cout << "Available gestures (1-13):\n";
    std::cout << "  1: happy        2: super-happy   3: sad          4: sleeping\n";
    std::cout << "  5: fart         6: confused      7: love         8: angry\n";
    std::cout << "  9: fretful     10: magic        11: wave        12: victory\n";
    std::cout << " 13: fail\n";
}

void listMouths() {
    std::cout << "Available mouths (0-30):\n";
    std::cout << "  0: zero         1: one           2: two          3: three\n";
    std::cout << "  4: four         5: five          6: six          7: seven\n";
    std::cout << "  8: eight        9: nine         10: smile       11: happy-open\n";
    std::cout << " 12: happy-closed 13: heart       14: big-surprise 15: small-surprise\n";
    std::cout << " 16: tongue-out  17: vamp1        18: vamp2       19: line\n";
    std::cout << " 20: confused     21: diagonal    22: sad         23: sad-open\n";
    std::cout << " 24: sad-closed   25: ok          26: x           27: interrogation\n";
    std::cout << " 28: thunder      29: culito      30: angry\n";
    std::cout << "A raw 0/1 binary pattern is also accepted (e.g. 001001001001001001001001001001):\n";
    std::cout << "it is read as a binary value, so missing digits are leading zeros (max 32).\n";
}

void listMelodies() {
    std::cout << "Available melodies (1-19):\n";
    std::cout << "  1: connection    2: disconnection  3: surprise      4: oh-oh\n";
    std::cout << "  5: oh-oh-2       6: cuddly         7: sleeping      8: happy\n";
    std::cout << "  9: super-happy  10: happy-short   11: sad         12: confused\n";
    std::cout << " 13: fart1        14: fart2         15: fart3       16: mode1\n";
    std::cout << " 17: mode2        18: mode3         19: button-pushed\n";
}

// Parse a name-or-id argument into a 0-based enum value.
// Returns -1 on error (unknown name or out-of-range id).
int parseNameOrId(const std::string &arg, const std::vector<std::string> &names, int maxId) {
    // Try numeric first
    try {
        int id = std::stoi(arg);
        if (id >= 0 && id <= maxId) return id;
        return -1;
    } catch (...) {
        // Not numeric, try name
    }
    // Try name (case-insensitive)
    std::string argLower = arg;
    std::transform(argLower.begin(), argLower.end(), argLower.begin(), ::tolower);
    for (size_t i = 0; i < names.size(); ++i) {
        if (names[i] == argLower) return static_cast<int>(i);
    }
    return -1;
}

// Name tables shared by the one-shot subcommands and the shell, so both
// parse names and ids identically (see docs/project/ZOWI_CLI_SHELL.md).
const std::vector<std::string> kGestureNames = {
    "happy", "super-happy", "sad", "sleeping", "fart", "confused",
    "love", "angry", "fretful", "magic", "wave", "victory", "fail"
};

const std::vector<std::string> kMouthNames = {
    "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine",
    "smile", "happy-open", "happy-closed", "heart", "big-surprise", "small-surprise",
    "tongue-out", "vamp1", "vamp2", "line", "confused", "diagonal",
    "sad", "sad-open", "sad-closed", "ok", "x", "interrogation",
    "thunder", "culito", "angry"
};

const std::vector<std::string> kMelodyNames = {
    "connection", "disconnection", "surprise", "oh-oh", "oh-oh-2",
    "cuddly", "sleeping", "happy", "super-happy", "happy-short",
    "sad", "confused", "fart1", "fart2", "fart3",
    "mode1", "mode2", "mode3", "button-pushed"
};

// Builders shared by the one-shot subcommands and the shell. Each returns
// false when the token is unknown; on success cmd holds the protocol string
// and desc a human-readable description for the "Sent: ..." line.

// Resolves the speed token (case-insensitive): slow/s, medium/m, fast/f.
bool resolveMovementSpeed(const std::string &token, zowi::MovementSpeed &spd) {
    std::string t = token;
    std::transform(t.begin(), t.end(), t.begin(), ::tolower);
    if (t == "slow" || t == "s") { spd = zowi::MovementSpeed::Slow; return true; }
    if (t == "fast" || t == "f") { spd = zowi::MovementSpeed::Fast; return true; }
    if (t == "medium" || t == "m") { spd = zowi::MovementSpeed::Medium; return true; }
    return false;
}

// Maps a movement name/alias to its firmware MoveID (1-20); 0 = unknown.
// All 20 firmware movements are exposed (see docs/firmware/PROTOCOL.md);
// sizes use each builder's default, matching the GUI pad.
int movementNameToId(const std::string &name) {
    if (name == "forward" || name == "fw") return 1;
    if (name == "backward" || name == "bk") return 2;
    if (name == "left" || name == "lf" || name == "turn-left") return 3;
    if (name == "right" || name == "rg" || name == "turn-right") return 4;
    if (name == "updown" || name == "ud") return 5;
    if (name == "moonwalker-left" || name == "ml") return 6;
    if (name == "moonwalker-right" || name == "mr") return 7;
    if (name == "swing" || name == "sw") return 8;
    if (name == "crusaito-forward" || name == "cf") return 9;
    if (name == "crusaito-backward" || name == "cb") return 10;
    if (name == "jump" || name == "jp") return 11;
    if (name == "flapping-left" || name == "fl") return 12;
    if (name == "flapping-right" || name == "fr") return 13;
    if (name == "tiptoe-swing" || name == "ts") return 14;
    if (name == "bend-forward" || name == "bf") return 15;
    if (name == "bend-backward" || name == "bb") return 16;
    if (name == "shake-leg-left" || name == "sl") return 17;
    if (name == "shake-leg-right" || name == "sr") return 18;
    if (name == "jitter" || name == "jt") return 19;
    if (name == "ascending-turn" || name == "at") return 20;
    return 0;
}

bool buildMoveCommand(const std::string &direction, const std::string &speed,
                      std::string &cmd, zowi::MovementSpeed *resolvedSpeed = nullptr) {
    zowi::MovementSpeed spd = zowi::MovementSpeed::Medium;
    if (!resolveMovementSpeed(speed, spd)) {
        std::cerr << "Unknown speed '" << speed << "'; using 'medium'.\n";
        spd = zowi::MovementSpeed::Medium;
    }
    if (resolvedSpeed) *resolvedSpeed = spd;

    std::string dirLower = direction;
    std::transform(dirLower.begin(), dirLower.end(), dirLower.begin(), ::tolower);

    // A raw firmware MoveID is accepted too (e.g. "move 11" == jump), like
    // gesture/mouth/sing accept ids. MoveID 0 is the home pose; the S command
    // (stop) already covers it, so cycling through it makes no sense.
    if (dirLower.find_first_not_of("0123456789") == std::string::npos) {
        try {
            const int id = std::stoi(dirLower);
            if (id == 0) {
                std::cerr << "MoveID 0 is the home pose; use 'stop' instead.\n";
                return false;
            }
            if (id > 20) {
                std::cerr << "MoveID " << id << " is out of range (1-20).\n";
                return false;
            }
            return buildMoveIdCommand(id, spd, cmd);
        } catch (...) {
            std::cerr << "MoveID out of range (1-20).\n";
            return false;
        }
    }

    const int id = movementNameToId(dirLower);
    if (id == 0) return false;
    return buildMoveIdCommand(id, spd, cmd);
}

bool buildGestureCommand(const std::string &token, std::string &cmd, std::string &desc) {
    // Gesture names are 0-based; the protocol is 1-based.
    int id = parseNameOrId(token, kGestureNames, 12);
    if (id < 0) return false;
    cmd = zowi::commandGesture(id + 1);
    desc = "gesture " + token;
    return true;
}

bool buildMouthCommand(const std::string &token, std::string &cmd, std::string &desc,
                       std::string *error = nullptr) {
    // Catalog id/name first (a 0/1 token whose value fits 0-30 stays an id,
    // e.g. "mouth 25"), except when the token is long enough to only make
    // sense as a raw pattern (25+ digits is no plausible id spelling).
    const bool binaryish = token.find_first_not_of("01") == std::string::npos;
    if (!binaryish || token.size() < 25) {
        int id = parseNameOrId(token, kMouthNames, 30);
        if (id >= 0) {
            cmd = zowi::commandMouthById(static_cast<zowi::MouthId>(id));
            desc = "mouth " + token;
            return true;
        }
    }
    // Raw pattern: the firmware's L command parses any binary value
    // (receiveLED → strtoul(arg, 2) → zowi.putMouth(matrix, false)). Missing
    // digits are leading zeros (value semantics), so the 30-bit matrix
    // patterns can be written without the 2 unused top bits.
    if (binaryish) {
        std::string raw;
        if (zowi::commandMouthFromBinary(token, raw)) {
            cmd = raw;
            desc = "mouth raw " + token;
            return true;
        }
        if (error)
            *error = "Binary pattern '" + token + "' has " + std::to_string(token.size()) +
                     " digits; the LED matrix accepts at most 32 (5x6 matrix + 2 unused top bits).";
        return false;
    }
    return false;
}

bool buildSingCommand(const std::string &token, std::string &cmd, std::string &desc) {
    // Melody names are 0-based; the enum value maps to the 1-based protocol id.
    int id = parseNameOrId(token, kMelodyNames, 18);
    if (id < 0) return false;
    cmd = zowi::commandSing(static_cast<zowi::MelodyId>(id));
    desc = "sing " + token;
    return true;
}

// ── Movement cycles helpers ─────────────────────────────────────────────────
// Waits for a pending stop's final ack so no in-flight &&A/&&F leaks into
// the next command's counters.
void awaitStopAck(QCoreApplication &qtApp, zowi::BluetoothApi &bt) {
    (void)bt;
    waitUntil(qtApp, 2000, []() {
        std::lock_guard<std::mutex> lock(g_mtx);
        return g_finalAck;
    });
}

// Sends one stop (S) and waits for its final ack.
void stopRobot(QCoreApplication &qtApp, zowi::BluetoothApi &bt) {
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        g_finalAck = false;
    }
    bt.send(zowi::commandStop());
    awaitStopAck(qtApp, bt);
}

// Runs one `M` movement through the shared zowi::MovementSequencer (fed from
// onDataReceived): waits for the &&A start marker, counts the per-cycle &&F
// acks, queues the stop mid-last-cycle (sequencer's shouldQueueStop()) and
// drains the stop's own acks. The robot runs exactly `cycles` cycles and
// ends stopped. Returns false if an ack stalled (the stop is sent anyway).
bool runMovementCycles(zowi::BluetoothApi &bt, QCoreApplication &qtApp,
                       const std::string &moveCmd, int cycles, zowi::MovementSpeed speed) {
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        g_finalAck = false;
        g_moveSequencer.start(cycles, speed);
    }
    bt.send(moveCmd);

    // Wait for the movement to actually start (M processed by the robot).
    if (!waitUntil(qtApp, g_moveSequencer.startTimeoutMs(), []() {
            std::lock_guard<std::mutex> lock(g_mtx);
            return g_moveSequencer.started();
        })) {
        std::cerr << "Movement command not acknowledged by the robot; aborting.\n";
        stopRobot(qtApp, bt);
        return false;
    }

    // Queue the stop as soon as the sequencer asks for it (after ack N-1, or
    // right after started() for a single cycle) so it lands mid-last-cycle.
    bool stopSent = false;
    auto queueStopWhenDue = [&]() {
        if (stopSent) return;
        bool due = false;
        {
            std::lock_guard<std::mutex> lock(g_mtx);
            due = g_moveSequencer.shouldQueueStop();
        }
        if (due) {
            {
                std::lock_guard<std::mutex> lock(g_mtx);
                g_finalAck = false;
            }
            bt.send(zowi::commandStop());
            stopSent = true;
        }
    };

    // Count the first cycles-1 per-cycle acks.
    for (int k = 1; k < cycles; ++k) {
        queueStopWhenDue();
        if (!waitUntil(qtApp, g_moveSequencer.cycleTimeoutMs(), [k]() {
                std::lock_guard<std::mutex> lock(g_mtx);
                return g_moveSequencer.completedCycles() >= k;
            })) {
            std::cerr << "Cycle " << k << "/" << cycles << " ack stalled; stopping the robot.\n";
            stopRobot(qtApp, bt);
            return false;
        }
        std::cout << "Cycle " << k << "/" << cycles << " completed." << std::endl;
    }
    queueStopWhenDue();

    // Confirm the last cycle.
    if (!waitUntil(qtApp, g_moveSequencer.cycleTimeoutMs(), [cycles]() {
            std::lock_guard<std::mutex> lock(g_mtx);
            return g_moveSequencer.completedCycles() >= cycles;
        })) {
        std::cerr << "Cycle " << cycles << "/" << cycles << " ack stalled.\n";
        return false;  // the stop is already queued and takes effect
    }
    std::cout << "Cycle " << cycles << "/" << cycles << " completed." << std::endl;

    // Let the stop's own &&A/&&F pass so nothing leaks into the next
    // movement's counters.
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        g_finalAck = false;
    }
    awaitStopAck(qtApp, bt);
    return true;
}

// Connect to the robot and send a single command, then disconnect.
// Returns 0 on success, 1 on error.
// Connection prelude shared by sendOneShotCommand() and runMove(): resolves
// the backend/target from the session, connects and waits for the robot to
// be ready. Returns a null bt on failure (the error is already printed);
// a non-empty boundTty requires the caller to run 'rfcomm release 0'.
struct OneShotLink {
    std::unique_ptr<zowi::BluetoothApi> bt;
    std::string boundTty;
};

OneShotLink connectOneShot(QCoreApplication &qtApp,
                           const std::string &address, const std::string &tty,
                           int baud, const std::string &backend, int timeout) {
    OneShotLink link;
    resetRobotState();

    zowi::SessionStore session("ZowiDesktop", "ZowiApp");

    std::string be = backend;
    if (be == "auto") {
        be = session.getString("activeZowiTransport");
        if (be == "bt") be = "bluetooth";
        if (be.empty()) be = "bluetooth";
    }

    const std::string targetAddr = address.empty()
                                       ? session.getString("activeZowiDeviceAddress")
                                       : address;
    if (targetAddr.empty()) {
        std::cerr << "No paired device found. Run 'connect' first or pass --address." << std::endl;
        return link;
    }

    std::string target;
    link.bt = prepareFlashBackend(be, targetAddr, tty, baud, target, link.boundTty);
    if (!link.bt) return link;

#ifdef ZOWI_HAVE_SERIAL
    const bool isUsb = (dynamic_cast<SerialBackend *>(link.bt.get()) != nullptr);
#else
    const bool isUsb = false;
#endif
    const int effTimeout = isUsb ? std::max(timeout, 8) : timeout;

#ifndef ZOWI_HAVE_NATIVE_BT
    if (auto *qtBt = dynamic_cast<zowi::QtBluetoothBackend *>(link.bt.get())) {
        std::cout << "Discovering " << target << "..." << std::endl;
        discoverDevice(qtApp, *qtBt, target, kDiscoveryTimeoutMs);
    }
#endif

    std::cout << "Connecting to " << target << "..." << std::endl;

    link.bt->onDataReceived([](const std::string &data) { onDataReceived(data); });
    link.bt->onConnectionChanged([](bool connected) {
        g_connected = connected;
        if (connected) {
            std::cout << "Connected." << std::endl;
        } else {
            std::cout << "Disconnected." << std::endl;
        }
    });
    link.bt->onError([](const std::string &msg) { std::cerr << "Error: " << msg << std::endl; });

    link.bt->connect(target);

    if (!waitUntil(qtApp, effTimeout * 1000, []() {
            std::lock_guard<std::mutex> lock(g_mtx);
            return g_connected;
        })) {
        std::cerr << "Could not connect to the robot within " << effTimeout << "s." << std::endl;
        link.bt->disconnect();
        if (!link.boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        link.bt = nullptr;
        return link;
    }

    // The robot resets and plays its connection animation right after the
    // link opens; commands sent during that window are swallowed. Wait until
    // it answers a request before sending the actual command.
    if (!waitForRobotReady(qtApp, *link.bt, (effTimeout + 2) * 1000)) {
        std::cerr << "Robot not ready (still booting?). Command not sent." << std::endl;
        link.bt->disconnect();
        if (!link.boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        link.bt = nullptr;
        return link;
    }

    if (!usbIdentityOk(qtApp, *link.bt, isUsb, (effTimeout + 2) * 1000)) {
        link.bt->disconnect();
        if (!link.boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        link.bt = nullptr;
        return link;
    }

    return link;
}

int sendOneShotCommand(int argc, char **argv,
                       const std::string &address, const std::string &tty,
                       int baud, const std::string &backend, int timeout,
                       const std::string &cmd, const std::string &cmdDesc) {
    QCoreApplication qtApp(argc, argv);
    OneShotLink link = connectOneShot(qtApp, address, tty, baud, backend, timeout);
    if (!link.bt) return 1;

    // Send the command and wait for final ack
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        g_finalAck = false;
    }
    link.bt->send(cmd);
    std::cout << "Sent: " << cmdDesc << std::endl;

    // Wait briefly for the final ack
    waitUntil(qtApp, 2000, []() {
        std::lock_guard<std::mutex> lock(g_mtx);
        return g_finalAck;
    });

    link.bt->disconnect();
    if (!link.boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
    return 0;
}

} // namespace

// ── move subcommand ─────────────────────────────────────────────────────────
int runMove(int argc, char **argv, const MoveArgs &a) {
    if (a.list) {
        listMovements();
        return 0;
    }

    if (a.direction.empty()) {
        std::cerr << "Direction required. Use --list to see directions, speeds and syntax." << std::endl;
        return 1;
    }

    if (a.cycles < 1) {
        std::cerr << "Cycles must be >= 1." << std::endl;
        return 1;
    }

    std::string cmd;
    zowi::MovementSpeed spd;
    if (!buildMoveCommand(a.direction, a.speed, cmd, &spd)) {
        std::cerr << "Unknown direction '" << a.direction << "'. Use --list to see available movements." << std::endl;
        return 1;
    }

    QCoreApplication qtApp(argc, argv);
    OneShotLink link = connectOneShot(qtApp, a.address, a.tty, a.baud, a.backend, a.timeout);
    if (!link.bt) return 1;

    std::cout << "Sent: move " << a.direction << " " << a.cycles << std::endl;
    const bool ok = runMovementCycles(*link.bt, qtApp, cmd, a.cycles, spd);

    link.bt->disconnect();
    if (!link.boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
    return ok ? 0 : 1;
}

// ── gesture subcommand ──────────────────────────────────────────────────────
int runGesture(int argc, char **argv, const GestureArgs &a) {
    if (a.list) {
        listGestures();
        return 0;
    }

    if (a.gesture.empty()) {
        std::cerr << "Gesture required. Use --list to see available gestures." << std::endl;
        return 1;
    }

    std::string cmd, desc;
    if (!buildGestureCommand(a.gesture, cmd, desc)) {
        std::cerr << "Unknown gesture '" << a.gesture << "'. Use --list to see available gestures." << std::endl;
        return 1;
    }

    return sendOneShotCommand(argc, argv, a.address, a.tty, a.baud, a.backend, a.timeout, cmd, desc);
}

// ── mouth subcommand ────────────────────────────────────────────────────────
int runMouth(int argc, char **argv, const MouthArgs &a) {
    if (a.list) {
        listMouths();
        return 0;
    }

    if (a.mouth.empty()) {
        std::cerr << "Mouth required. Use --list to see available mouths." << std::endl;
        return 1;
    }

    std::string cmd, desc;
    std::string mouthError;
    if (!buildMouthCommand(a.mouth, cmd, desc, &mouthError)) {
        if (!mouthError.empty())
            std::cerr << mouthError << std::endl;
        else
            std::cerr << "Unknown mouth '" << a.mouth << "'. Use --list to see available mouths." << std::endl;
        return 1;
    }

    return sendOneShotCommand(argc, argv, a.address, a.tty, a.baud, a.backend, a.timeout, cmd, desc);
}

// ── sing subcommand ─────────────────────────────────────────────────────────
int runSing(int argc, char **argv, const SingArgs &a) {
    if (a.list) {
        listMelodies();
        return 0;
    }

    if (a.melody.empty()) {
        std::cerr << "Melody required. Use --list to see available melodies." << std::endl;
        return 1;
    }

    std::string cmd, desc;
    if (!buildSingCommand(a.melody, cmd, desc)) {
        std::cerr << "Unknown melody '" << a.melody << "'. Use --list to see available melodies." << std::endl;
        return 1;
    }

    return sendOneShotCommand(argc, argv, a.address, a.tty, a.baud, a.backend, a.timeout, cmd, desc);
}

// ── shell subcommand ────────────────────────────────────────────────────────
// Connect once, then read command lines from stdin and execute each against
// the open connection. Interactive (TTY) or batch (piped) via the same loop.
// See docs/project/ZOWI_CLI_SHELL.md for the design.
namespace {

void printShellStatus() {
    std::lock_guard<std::mutex> lock(g_mtx);
    if (!g_robotName.empty()) std::cout << "  Name:    " << g_robotName << std::endl;
    else std::cout << "  Name:    (not received)" << std::endl;
    if (!g_appId.empty()) std::cout << "  App ID:  " << g_appId << std::endl;
    else std::cout << "  App ID:  (not received)" << std::endl;
    if (g_battery >= 0) std::cout << "  Battery: " << g_battery << "%" << std::endl;
    else std::cout << "  Battery: (not received)" << std::endl;
}

bool shellConnected() {
    std::lock_guard<std::mutex> lock(g_mtx);
    return g_connected;
}

void printShellHelp() {
    std::cout << "Commands:\n"
                 "  move <dir> [cycles] [speed]\n"
                 "                       dir: movement name, 2-letter alias or MoveID\n"
                 "                       1-20 — same catalog as 'zowi_cli move --list':\n"
                 "                       forward/fw, backward/bk, left/lf, right/rg,\n"
                 "                       updown/ud, moonwalker-left/ml, moonwalker-right/mr,\n"
                 "                       swing/sw, crusaito-forward/cf, crusaito-backward/cb,\n"
                 "                       jump/jp, flapping-left/fl, flapping-right/fr,\n"
                 "                       tiptoe-swing/ts, bend-forward/bf, bend-backward/bb,\n"
                 "                       shake-leg-left/sl, shake-leg-right/sr, jitter/jt,\n"
                 "                       ascending-turn/at\n"
                 "                       cycles: >= 1, default 1; speed: slow/s, medium/m,\n"
                 "                       fast/f (default medium). The robot stops after the\n"
                 "                       requested cycles.\n"
                 "  gesture <name|id>    e.g. gesture happy, gesture 1\n"
                 "  mouth <name|id|0/1>  e.g. mouth heart, mouth 13,\n"
                 "                       mouth 001001001001001001001001001001 (raw,\n"
                 "                       missing digits are leading zeros)\n"
                 "  sing <name|id>       e.g. sing connection, sing 1\n"
                 "  stop                 stop the current movement\n"
                 "  status               show cached robot identity\n"
                 "  help                 this summary\n"
                 "  quit (exit, q)       disconnect and leave\n"
                 "Lines starting with # are comments.\n";
}

} // namespace

int runShell(int argc, char **argv, const ShellArgs &a)
{
    QCoreApplication qtApp(argc, argv);
    resetRobotState();

    zowi::SessionStore session("ZowiDesktop", "ZowiApp");

    // Pick the backend: explicit --backend, else the transport used at
    // connect time, else Bluetooth by default.
    std::string be = a.backend;
    if (be == "auto") {
        be = session.getString("activeZowiTransport");
        if (be == "bt") be = "bluetooth";
        if (be.empty()) be = "bluetooth";
    }

    const std::string targetAddr = a.address.empty()
                                       ? session.getString("activeZowiDeviceAddress")
                                       : a.address;
    if (targetAddr.empty()) {
        std::cerr << "No paired device found. Run 'connect' first or pass --address." << std::endl;
        return 1;
    }

    std::string target, boundTty;
    auto bt = prepareFlashBackend(be, targetAddr, a.tty, a.baud, target, boundTty);
    if (!bt) return 1;

    // Over USB the robot takes a while to boot and start emitting data, so give
    // it a longer default timeout (8s) unless the user asked for more.
#ifdef ZOWI_HAVE_SERIAL
    const bool isUsb = (dynamic_cast<SerialBackend *>(bt.get()) != nullptr);
#else
    const bool isUsb = false;
#endif
    const int effTimeout = isUsb ? std::max(a.timeout, 8) : a.timeout;

#ifndef ZOWI_HAVE_NATIVE_BT
    if (auto *qtBt = dynamic_cast<zowi::QtBluetoothBackend *>(bt.get())) {
        std::cout << "Discovering " << target << "..." << std::endl;
        discoverDevice(qtApp, *qtBt, target, kDiscoveryTimeoutMs);
    }
#endif

    std::cout << "Connecting to " << target << "..." << std::endl;

    bt->onDataReceived([](const std::string &data) { onDataReceived(data); });
    bt->onConnectionChanged([](bool connected) {
        g_connected = connected;
        if (connected) {
            std::cout << "Connected." << std::endl;
        } else {
            std::cout << "\nDisconnected." << std::endl;
        }
    });
    bt->onError([&](const std::string &msg) { std::cerr << "Error: " << msg << std::endl; });

    bt->connect(target);

    if (!waitUntil(qtApp, effTimeout * 1000, []() { return shellConnected(); })) {
        std::cerr << "Could not connect to the robot within " << effTimeout << "s." << std::endl;
        bt->disconnect();
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 1;
    }

    // Identify the robot so the session context is visible up front (and so
    // the prompt can show its name). waitForRobotIdentity re-requests every
    // 500 ms until the full identity arrives or its window (floored at 10 s)
    // closes — the first request is often lost to the boot cycle.
    if (!usbIdentityOk(qtApp, *bt, isUsb, (effTimeout + 2) * 1000)) {
        bt->disconnect();
        if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
        return 1;
    }
    waitForRobotIdentity(qtApp, *bt, (effTimeout + 2) * 1000);
    printShellStatus();
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        if (g_battery >= 0 && g_battery < lowBatteryThreshold()) {
            std::cout << "Warning: battery is low (" << g_battery << "%). Consider recharging.\n";
        }
    }

    const bool interactive = isatty(g_stdinFd) != 0;

    // Prompt shows which robot this session talks to; fall back to the
    // generic name when identification never completed.
    std::string prompt = "ZOWI_CLI:";
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        prompt += g_robotName.empty() ? std::string("Zowi") : g_robotName;
    }
    prompt += "> ";

    if (interactive) {
        std::cout << "Type 'help' for the command list, 'quit' to disconnect.\n";
    }

    // Interactive: up/down recall the lines typed in this session. The line is typed in
    // raw terminal mode, so the terminal is restored on exit and on Ctrl-C (which ends
    // the shell). Piped scripts keep the plain line reading.
    zowi::ShellHistory history;
    if (interactive) {
        std::atexit(disableRawMode);
        std::signal(SIGINT, [](int) {
            g_quit.store(true);
            disableRawMode();
        });
    }

    while (true) {
        std::string line;
        if (interactive) {
            if (!readShellLine(prompt, history, line)) break;  // Ctrl-D, Ctrl-C or end of input
        } else if (!std::getline(std::cin, line)) {
            break;  // EOF
        }

        // Trim; skip empty lines and '#' comments.
        const auto first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) continue;
        line.erase(0, first);
        if (line[0] == '#') continue;
        history.add(line);

        if (!shellConnected()) {
            std::cout << "Connection lost." << std::endl;
            break;
        }

        // Split into verb + whitespace-separated arguments.
        std::vector<std::string> tokens;
        {
            std::istringstream iss(line);
            std::string tok;
            while (iss >> tok) tokens.push_back(tok);
        }
        std::string verb = tokens[0];
        std::transform(verb.begin(), verb.end(), verb.begin(), ::tolower);

        if (verb == "quit" || verb == "exit" || verb == "q") break;

        if (verb == "help") {
            printShellHelp();
            continue;
        }

        if (verb == "status") {
            printShellStatus();
            continue;
        }

        std::string cmd, desc;
        if (verb == "move") {
            // move <dir> [cycles] [speed] — cycles default 1; the robot stops
            // automatically after the requested gait cycles.
            const std::string dir = tokens.size() > 1 ? tokens[1] : "";
            if (dir.empty()) {
                std::cerr << "Usage: move <dir> [cycles] [speed]. 'help' lists the directions." << std::endl;
                continue;
            }
            const size_t extra = tokens.size() - 2;
            const auto isPositiveInt = [](const std::string &t) {
                return !t.empty() && t.find_first_not_of("0123456789") == std::string::npos;
            };
            int cycles = 1;
            std::string speed = "medium";
            bool ok = extra <= 2;
            if (ok && extra >= 1) {
                if (isPositiveInt(tokens[2])) cycles = std::stoi(tokens[2]);
                else if (extra == 1) speed = tokens[2];
                else ok = false;
            }
            if (ok && extra == 2) {
                if (!isPositiveInt(tokens[2]) || isPositiveInt(tokens[3])) ok = false;
                else { cycles = std::stoi(tokens[2]); speed = tokens[3]; }
            }
            if (!ok || cycles < 1) {
                std::cerr << "Usage: move <dir> [cycles] [speed] (cycles >= 1). 'help' lists the directions." << std::endl;
                continue;
            }
            zowi::MovementSpeed spd;
            if (!buildMoveCommand(dir, speed, cmd, &spd)) {
                std::cerr << "Unknown direction '" << dir << "'. 'help' lists the directions." << std::endl;
                continue;
            }
            std::cout << "Sent: move " << dir << " " << cycles << std::endl;
            runMovementCycles(*bt, qtApp, cmd, cycles, spd);
            continue;
        } else if (verb == "gesture") {
            if (tokens.size() < 2 || !buildGestureCommand(tokens[1], cmd, desc)) {
                std::cerr << "Unknown gesture. Use 'zowi_cli gesture --list' for the names." << std::endl;
                continue;
            }
        } else if (verb == "mouth") {
            std::string mouthError;
            if (tokens.size() < 2 || !buildMouthCommand(tokens[1], cmd, desc, &mouthError)) {
                if (!mouthError.empty())
                    std::cerr << mouthError << std::endl;
                else
                    std::cerr << "Unknown mouth. Use 'zowi_cli mouth --list' for the names." << std::endl;
                continue;
            }
        } else if (verb == "sing") {
            if (tokens.size() < 2 || !buildSingCommand(tokens[1], cmd, desc)) {
                std::cerr << "Unknown melody. Use 'zowi_cli sing --list' for the names." << std::endl;
                continue;
            }
        } else if (verb == "stop") {
            cmd = zowi::commandStop();
            desc = "stop";
        } else {
            std::cerr << "Unknown command '" << verb << "'. Type 'help' for the command list." << std::endl;
            continue;
        }

        // Send and wait briefly for the final ack so the robot is not flooded.
        {
            std::lock_guard<std::mutex> lock(g_mtx);
            g_finalAck = false;
        }
        bt->send(cmd);
        std::cout << "Sent: " << desc << std::endl;
        waitUntil(qtApp, 2000, []() {
            std::lock_guard<std::mutex> lock(g_mtx);
            return g_finalAck;
        });
        qtApp.processEvents();
    }

    if (bt->isConnected()) {
        bt->send(zowi::commandStop());
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
    }
    bt->disconnect();
    if (!boundTty.empty()) [[maybe_unused]] int ret = std::system("rfcomm release 0");
    std::cout << "\nDisconnected. Bye!" << std::endl;
    return 0;
}

} // namespace zowi_cli
