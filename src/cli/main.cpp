#include <iostream>
#include <string>

#include <CLI/CLI.hpp>

#include "cli_state.h"
#include "cli_util.h"
#include "cli_commands.h"

// Default for the robot-facing --timeout options (bounds the Bluetooth SPP
// connect phase and the robot-data wait). The HC-05 on the robot can take
// longer than 3 s to establish SPP, so the floor is 5 s; per-command -t
// overrides it. Not used by `scan` (scan duration) or the firmware commands
// (10 s confirmation waits).
constexpr int kDefaultRobotTimeout = 5;

int main(int argc, char **argv)
{
    CLI::App app{"Zowi Desktop CLI"};
    app.set_version_flag("--version", std::string(ZOWI_VERSION));

    // ── session subcommand ────────────────────────────────────
    auto *sessionCmd = app.add_subcommand("session", "Manage session data");
    auto *getSession = sessionCmd->add_subcommand("get", "Get a session value");
    auto *setSession = sessionCmd->add_subcommand("set", "Set a session value");
    auto *clearSession = sessionCmd->add_subcommand("clear", "Clear all session data");
    auto *listSession = sessionCmd->add_subcommand("list", "List all session keys and values");

    zowi_cli::SessionArgs sessionArgs;
    getSession->add_option("key", sessionArgs.getKey, "Key to read")->required();
    setSession->add_option("key", sessionArgs.setKey, "Key to write")->required();
    setSession->add_option("value", sessionArgs.setValue, "Value to write")->required();
    getSession->final_callback([&]() { sessionArgs.get = true; });
    setSession->final_callback([&]() { sessionArgs.set = true; });
    clearSession->final_callback([&]() { sessionArgs.clear = true; });
    listSession->final_callback([&]() { sessionArgs.list = true; });

    // ── ranking subcommand (admin only: the GUI cannot delete rankings) ──
    auto *rankingCmd = app.add_subcommand("ranking", "Inspect or clear the local global ranking (admin)");
    auto *rankingList = rankingCmd->add_subcommand("list", "List every player with their total");
    auto *rankingClear = rankingCmd->add_subcommand("clear", "Delete one player or the whole ranking");

    zowi_cli::RankingArgs rankingArgs;
    rankingClear->add_option("player", rankingArgs.player, "Player-123 | 123 | all")->default_val("all");
    rankingList->final_callback([&]() { rankingArgs.list = true; });
    rankingClear->final_callback([&]() { rankingArgs.clear = true; });

    // ── achievements subcommand (admin: inspect, unlock or reset the progress) ──
    auto *achCmd = app.add_subcommand("achievements", "Inspect, unlock or reset the achievements");
    auto *achList = achCmd->add_subcommand("list", "List every achievement and whether it is unlocked");
    auto *achUnlock = achCmd->add_subcommand("unlock", "Unlock one achievement or all of them");
    auto *achLock = achCmd->add_subcommand("lock", "Lock one achievement again (its usage counters are kept; 'reset' starts over)");
    auto *achReset = achCmd->add_subcommand("reset", "Back to the initial state (rankings are not touched)");

    zowi_cli::AchievementsArgs achArgs;
    achUnlock->add_option("id", achArgs.id, "Achievement id (e.g. crusaito) | all")->default_val("all");
    achList->final_callback([&]() { achArgs.list = true; });
    achUnlock->final_callback([&]() { achArgs.unlock = true; });
    achLock->add_option("id", achArgs.id, "Achievement id (e.g. flapping)")->required();
    achLock->final_callback([&]() { achArgs.lock = true; });
    achReset->final_callback([&]() { achArgs.reset = true; });
    auto *achLayer = achCmd->add_subcommand("layer", "Turn the whole achievements layer on or off (no argument: show)");
    auto *achLocking = achCmd->add_subcommand("locking", "Turn the content locking on or off (no argument: show)");
    achLayer->add_option("state", achArgs.layerState, "on | off | default")->default_val("");
    achLocking->add_option("state", achArgs.lockingState, "on | off | default")->default_val("");
    achLayer->final_callback([&]() { achArgs.layer = true; });
    achLocking->final_callback([&]() { achArgs.locking = true; });

    // ── projects subcommand (admin: lift the time blockade of the quizzes) ──
    auto *projCmd = app.add_subcommand("projects", "Manage the project quizzes");
    auto *projUnblock = projCmd->add_subcommand("unblock", "Lift the waiting time after a failed quiz (one project or all)");
    zowi_cli::ProjectsArgs projArgs;
    projUnblock->add_option("id", projArgs.id, "Project id (e.g. bio1) | all")->default_val("all");
    projUnblock->add_flag("--yes,-y", projArgs.yes, "Delete also the waits that already ended, without asking");
    projUnblock->final_callback([&]() { projArgs.unblock = true; });
    auto *projWait = projCmd->add_subcommand("quiz-wait", "Turn the waiting time after a failed quiz on or off (no argument: show)");
    projWait->add_option("state", projArgs.quizWaitState, "on | off | default")->default_val("");
    projWait->final_callback([&]() { projArgs.quizWait = true; });

    // ── translate subcommand ──────────────────────────────────
    auto *translateCmd = app.add_subcommand("translate", "Translate a string");
    zowi_cli::TranslateArgs translateArgs;
    translateCmd->add_option("--locale,-l", translateArgs.locale, "Locale (es_ES, ca_ES, va_ES, en_US, ...)")->default_val("es_ES");
    translateCmd->add_option("--context,-c", translateArgs.context, "Context (e.g. WelcomeScreen.qml)")->default_val("");
    translateCmd->add_option("--source,-s", translateArgs.source, "Source text to translate")->required();

    // ── config subcommand ─────────────────────────────────────
    auto *configCmd = app.add_subcommand("config", "Read config values");
    auto *configGet = configCmd->add_subcommand("get", "Get a config value");
    auto *configList = configCmd->add_subcommand("list", "List all config keys and values");
    auto *configSources = configCmd->add_subcommand("sources", "Show each key with its value, the layer it comes from, and ignored values");

    zowi_cli::ConfigArgs configArgs;
    configGet->add_option("key", configArgs.key, "Config key to read")->required();
    configGet->final_callback([&]() { configArgs.get = true; });
    configList->final_callback([&]() { configArgs.list = true; });
    configSources->final_callback([&]() { configArgs.sources = true; });

    // ── logs subcommand ───────────────────────────────────────
    auto *logsCmd = app.add_subcommand("logs", "Read the daily logs of zowi_cli and the GUI (ZowiCLI-DATE.log, ZowiDesktop-DATE.log)");
    zowi_cli::LogsArgs logsArgs;
    logsCmd->add_flag("--path", logsArgs.path, "Print the log folder and the file names of the day, then stop");
    logsCmd->add_option("--tail", logsArgs.tail, "Show the last N lines")->default_val(50)->check(CLI::PositiveNumber);
    logsCmd->add_option("--day", logsArgs.day, "Day to read, YYYY-MM-DD (default: today)")->default_val("");
    logsCmd->add_flag("--errors", logsArgs.errors, "Only warnings and errors");
    logsCmd->add_option("--source", logsArgs.source, "Which log: cli, gui or all")->default_val("all")->check(CLI::IsMember({"cli", "gui", "all"}));

    // ── doctor subcommand ─────────────────────────────────────
    auto *doctorCmd = app.add_subcommand("doctor", "Check this machine, the configuration, the saved data and the robot (read only). Exit code: 0 all ok, 1 warnings, 2 failures");
    zowi_cli::DoctorArgs doctorArgs;
    doctorCmd->add_flag("--json", doctorArgs.json, "Print the result as JSON (for scripts and bug reports)");
    doctorCmd->add_flag("--network", doctorArgs.network, "Also check that GitHub and the EduTicTac index answer (the only network use of doctor)");

    // ── support-bundle subcommand ─────────────────────────────
    auto *supportCmd = app.add_subcommand("support-bundle", "Pack the diagnostics, the settings and the recent logs into one zip file for support");
    zowi_cli::SupportArgs supportArgs;
    supportCmd->add_option("--days", supportArgs.days, "Logs of the last N days, today included")->default_val(7)->check(CLI::PositiveNumber);
    supportCmd->add_option("--out,-o", supportArgs.out, "Zip file to write (default: ZowiSupport-<date>.zip in this folder)")->default_val("");

    // ── version subcommand ────────────────────────────────────
    auto *versionCmd = app.add_subcommand("version", "Print the version; --check asks the update server whether a newer one exists\nExit code with --check: 0 up to date, 1 a new version exists, 2 the check failed");
    zowi_cli::VersionArgs versionArgs;
    versionCmd->add_flag("--check", versionArgs.check, "Look for a newer version (needs the network)");

    // ── ports subcommand ──────────────────────────────────────
    auto *portsCmd = app.add_subcommand("ports", "List available USB serial ports (/dev/ttyUSB*, /dev/ttyACM*)\nUse one of these with 'restore'/'alarm'/'adivinawi' via --backend usb --tty <port>.");

    // ── scan subcommand ───────────────────────────────────────
    auto *scanCmd = app.add_subcommand("scan", "Scan for nearby Zowi robots (5s)\nFilters by name and MAC prefix by default.\nUses BlueZ D-Bus; no root needed.");
    zowi_cli::ScanArgs scanArgs;
    scanCmd->add_option("--timeout,-t", scanArgs.timeout, "Scan duration in seconds")->default_val(5);
    scanCmd->add_flag("--no-filter-name", scanArgs.filterName, "Disable filtering by Zowi name");
    scanCmd->add_flag("--no-filter-mac", scanArgs.filterMac, "Disable filtering by MAC prefix");

    // ── connect subcommand ────────────────────────────────────
    auto *connectCmd = app.add_subcommand("connect", "Connect to a Zowi robot by Bluetooth address (or USB serial)\nReceives robot name, app ID, and battery level.\nUses BlueZ D-Bus by default (no root needed); add --backend usb --tty /dev/ttyUSB0 for USB.");
    zowi_cli::ConnectArgs connectArgs;
    connectCmd->add_flag("--scan", connectArgs.scan, "Scan for Zowi robots first (5s), then connect to one of them (the first one found unless -n says otherwise)");
    connectCmd->add_option("address", connectArgs.address, "Bluetooth MAC address (e.g. B4:9D:0B:32:41:0E) or USB TTY path (e.g. /dev/ttyUSB0); leave it out with --scan");
    connectCmd->add_option("--number,-n", connectArgs.number, "With --scan: which robot of the scan list to connect to, in the order they were found (1 = first)")->default_val(1)->check(CLI::PositiveNumber)->needs("--scan");
    connectCmd->get_option("address")->excludes(connectCmd->get_option("--scan"));
    connectCmd->add_option("--timeout,-t", connectArgs.timeout, "Timeout waiting for robot data (seconds)")->default_val(kDefaultRobotTimeout);
    connectCmd->add_option("--backend", connectArgs.backend, "Backend: 'auto' (default), 'bluetooth' (BlueZ SPP, no root), 'usb' (USB serial, no Bluetooth)")->default_val("auto");
    connectCmd->add_option("--tty", connectArgs.tty, "Serial TTY to use for USB (e.g. /dev/ttyUSB0)")->default_val("");
    connectCmd->add_option("--baud", connectArgs.baud, "Serial baud rate (control firmware uses 115200; 57600 is only for the USB bootloader/flashing)")->default_val(115200);

    // ── rename subcommand ─────────────────────────────────────
    auto *renameCmd = app.add_subcommand("rename", "Rename the connected Zowi robot\nConnects to the saved device, sends the rename command, and saves the new name.");
    zowi_cli::RenameArgs renameArgs;
    renameCmd->add_option("name", renameArgs.name, "New name for the robot: letters A-Z only (no accents, ñ, digits or spaces), at most 10 characters")->required();
    renameCmd->add_option("--timeout,-t", renameArgs.timeout, "Timeout waiting for robot response (seconds)")->default_val(kDefaultRobotTimeout);
    renameCmd->add_option("--backend", renameArgs.backend, "Backend: 'auto' (uses the registered transport), 'bluetooth', or 'usb'")->default_val("auto");
    renameCmd->add_option("--tty", renameArgs.tty, "Serial TTY to use for USB (e.g. /dev/ttyUSB0)")->default_val("");
    renameCmd->add_option("--baud", renameArgs.baud, "Serial baud rate (control firmware uses 115200; 57600 is only for the USB bootloader/flashing)")->default_val(115200);

    // ── disconnect subcommand ─────────────────────────────────
    auto *disconnectCmd = app.add_subcommand("disconnect", "Disconnect and remove the Zowi robot from the system Bluetooth paired devices\nClears all saved pairing data and removes the device from BlueZ.");

    // ── status subcommand ─────────────────────────────────────
    auto *statusCmd = app.add_subcommand("status", "Show current Zowi connection status\nUses the registered transport (USB or Bluetooth); override with --backend/--tty.");
    zowi_cli::StatusArgs statusArgs;
    statusCmd->add_option("--timeout,-t", statusArgs.timeout, "Timeout waiting for robot data (seconds)")->default_val(kDefaultRobotTimeout);
    statusCmd->add_option("--backend", statusArgs.backend, "Backend: 'auto' (uses the registered transport), 'bluetooth', or 'usb'")->default_val("auto");
    statusCmd->add_option("--tty", statusArgs.tty, "Serial TTY to use for USB (e.g. /dev/ttyUSB0)")->default_val("");
    statusCmd->add_option("--baud", statusArgs.baud, "Serial baud rate (control firmware uses 115200; 57600 is only for the USB bootloader/flashing)")->default_val(115200);

    // ── restore subcommand ────────────────────────────────────
    auto *restoreCmd = app.add_subcommand("restore", "Restore the original factory firmware to the paired Zowi robot\nUploads the bundled ZOWI_BASE_v2.hex file unless a custom path is provided.");
    zowi_cli::FirmwareArgs restoreArgs;
    restoreArgs.firmwarePath = zowi_cli::kFactoryFirmwarePath;
    restoreArgs.protocol = "stk";
    restoreCmd->add_option("--firmware,-f", restoreArgs.firmwarePath, "Path to the firmware .hex file to upload")->default_val(zowi_cli::kFactoryFirmwarePath);
    restoreCmd->add_option("--timeout,-t", restoreArgs.timeout, "Seconds to wait for firmware restore confirmation")->default_val(10);
    restoreCmd->add_option("--battery-timeout", restoreArgs.batteryTimeout, "Seconds to wait for a battery reading before uploading")->default_val(2);
    restoreCmd->add_flag("--force-low-battery", restoreArgs.forceLowBattery, "Continue even if the reported battery level is below the low-battery threshold (low_battery_threshold, default 50%)");
    restoreCmd->add_option("--protocol", restoreArgs.protocol, "Upload protocol: 'raw' (stream HEX to custom bootloader) or 'stk' (STK500v1)")->default_val("stk");
    restoreCmd->add_option("--tty", restoreArgs.tty, "Serial TTY to use for flashing (e.g. /dev/rfcomm0 or /dev/ttyUSB0). If omitted, one is bound (serial) or auto-picked (usb).")->default_val("");
    restoreCmd->add_option("--baud", restoreArgs.baud, "Serial baud rate (USB Optiboot default: 115200)")->default_val(115200);
    restoreCmd->add_option("--address,-a", restoreArgs.address, "Robot Bluetooth address (overrides the paired device from the session)")->default_val("");
    restoreCmd->add_option("--backend", restoreArgs.backend, "Backend: 'auto' (default, BlueZ SPP), 'bluetooth' (BlueZ SPP, no root), 'serial' (RFCOMM TTY, needs root/setcap), 'usb' (USB serial, no Bluetooth)")->default_val("auto");

    // ── alarm subcommand ──────────────────────────────────────
    auto *alarmCmd = app.add_subcommand("alarm", "Install the Robot Alarm firmware on the paired Zowi robot\nUploads the bundled ZOWI_Alarm_v2.hex file unless a custom path is provided.");
    zowi_cli::FirmwareArgs alarmArgs;
    alarmArgs.firmwarePath = zowi_cli::kAlarmFirmwarePath;
    alarmArgs.protocol = "stk";
    alarmCmd->add_option("--firmware,-f", alarmArgs.firmwarePath, "Path to the alarm firmware .hex file to upload")->default_val(zowi_cli::kAlarmFirmwarePath);
    alarmCmd->add_option("--timeout,-t", alarmArgs.timeout, "Seconds to wait for alarm firmware confirmation")->default_val(10);
    alarmCmd->add_option("--battery-timeout", alarmArgs.batteryTimeout, "Seconds to wait for a battery reading before uploading")->default_val(2);
    alarmCmd->add_flag("--force-low-battery", alarmArgs.forceLowBattery, "Continue even if the reported battery level is below the low-battery threshold (low_battery_threshold, default 50%)");
    alarmCmd->add_option("--protocol", alarmArgs.protocol, "Upload protocol: 'raw' (stream HEX to custom bootloader) or 'stk' (STK500v1)")->default_val("stk");
    alarmCmd->add_option("--tty", alarmArgs.tty, "Serial TTY to use for flashing (e.g. /dev/rfcomm0 or /dev/ttyUSB0). If omitted, one is bound (serial) or auto-picked (usb).")->default_val("");
    alarmCmd->add_option("--baud", alarmArgs.baud, "Serial baud rate (USB Optiboot default: 115200)")->default_val(115200);
    alarmCmd->add_option("--address,-a", alarmArgs.address, "Robot Bluetooth address (overrides the paired device from the session)")->default_val("");
    alarmCmd->add_option("--backend", alarmArgs.backend, "Backend: 'auto' (default, BlueZ SPP), 'bluetooth' (BlueZ SPP, no root), 'serial' (RFCOMM TTY, needs root/setcap), 'usb' (USB serial, no Bluetooth)")->default_val("auto");

    // ── adivinawi subcommand ──────────────────────────────────
    auto *adivinawiCmd = app.add_subcommand("adivinawi", "Install the Adivinawi game firmware on the paired Zowi robot\nUploads the bundled ZOWI_Adivinawi_v2.hex file unless a custom path is provided.");
    zowi_cli::FirmwareArgs adivinawiArgs;
    adivinawiArgs.firmwarePath = zowi_cli::kAdivinawiFirmwarePath;
    adivinawiArgs.protocol = "stk";
    adivinawiCmd->add_option("--firmware,-f", adivinawiArgs.firmwarePath, "Path to the adivinawi firmware .hex file to upload")->default_val(zowi_cli::kAdivinawiFirmwarePath);
    adivinawiCmd->add_option("--timeout,-t", adivinawiArgs.timeout, "Seconds to wait for adivinawi firmware confirmation")->default_val(10);
    adivinawiCmd->add_option("--battery-timeout", adivinawiArgs.batteryTimeout, "Seconds to wait for a battery reading before uploading")->default_val(2);
    adivinawiCmd->add_flag("--force-low-battery", adivinawiArgs.forceLowBattery, "Continue even if the reported battery level is below the low-battery threshold (low_battery_threshold, default 50%)");
    adivinawiCmd->add_option("--protocol", adivinawiArgs.protocol, "Upload protocol: 'raw' (stream HEX to custom bootloader) or 'stk' (STK500v1)")->default_val("stk");
    adivinawiCmd->add_option("--tty", adivinawiArgs.tty, "Serial TTY to use for flashing (e.g. /dev/rfcomm0 or /dev/ttyUSB0). If omitted, one is bound (serial) or auto-picked (usb).")->default_val("");
    adivinawiCmd->add_option("--baud", adivinawiArgs.baud, "Serial baud rate (USB Optiboot default: 115200)")->default_val(115200);
    adivinawiCmd->add_option("--address,-a", adivinawiArgs.address, "Robot Bluetooth address (overrides the paired device from the session)")->default_val("");
    adivinawiCmd->add_option("--backend", adivinawiArgs.backend, "Backend: 'auto' (default, BlueZ SPP), 'bluetooth' (BlueZ SPP, no root), 'serial' (RFCOMM TTY, needs root/setcap), 'usb' (USB serial, no Bluetooth)")->default_val("auto");

    // ── control subcommand ───────────────────────────────────
    auto *controlCmd = app.add_subcommand("control", "Interactive keyboard minigame to drive the Zowi robot\nUse the arrow keys/WASD to move, Q/E to turn, and the mnemonic action keys\n(j=Jump, u=UpDown, v=Swing, t=TiptoeSwing, f/r=Flapping, b/g=Bend,\nk/o=ShakeLeg, 1/2/3=Crusaito/AscendingTurn); press ESC or Ctrl+C to quit.\nConnects to the paired device (or --address). Add --backend usb --tty /dev/ttyUSB0 for USB.");
    zowi_cli::ControlArgs controlArgs;
    controlCmd->add_option("--address,-a", controlArgs.address, "Robot Bluetooth address (overrides the paired device from the session) or USB TTY path (e.g. /dev/ttyUSB0)")->default_val("");
    controlCmd->add_option("--speed", controlArgs.speed, "Movement speed: slow, medium, fast")->default_val("medium");
    controlCmd->add_option("--timeout,-t", controlArgs.timeout, "Timeout waiting for connection (seconds)")->default_val(kDefaultRobotTimeout);
    controlCmd->add_option("--backend", controlArgs.backend, "Backend: 'auto' (uses the registered transport), 'bluetooth', or 'usb'")->default_val("auto");
    controlCmd->add_option("--tty", controlArgs.tty, "Serial TTY to use for USB (e.g. /dev/ttyUSB0)")->default_val("");
    controlCmd->add_option("--baud", controlArgs.baud, "Serial baud rate (control firmware uses 115200; 57600 is only for the USB bootloader/flashing)")->default_val(115200);

    // ── calibrate subcommand ────────────────────────────────
    auto *calibCmd = app.add_subcommand("calibrate", "Calibrate Zowi servo trims (C/G protocol)\nInteractive wizard by default; pass all four trims to apply them non-interactively.\nTrims are clamped to +/-30 degrees.");
    zowi_cli::CalibrateArgs calibArgs;
    calibCmd->add_option("--address,-a", calibArgs.address, "Robot Bluetooth address (overrides the paired device from the session) or USB TTY path (e.g. /dev/ttyUSB0)")->default_val("");
    calibCmd->add_option("--timeout,-t", calibArgs.timeout, "Timeout waiting for connection (seconds)")->default_val(kDefaultRobotTimeout);
    calibCmd->add_option("--backend", calibArgs.backend, "Backend: 'auto' (uses the registered transport), 'bluetooth', or 'usb'")->default_val("auto");
    calibCmd->add_option("--tty", calibArgs.tty, "Serial TTY to use for USB (e.g. /dev/ttyUSB0)")->default_val("");
    calibCmd->add_option("--baud", calibArgs.baud, "Serial baud rate (control firmware uses 115200; 57600 is only for the USB bootloader/flashing)")->default_val(115200);
    calibCmd->add_flag("--no-victory,-N", calibArgs.noVictory, "Skip the victory animation when calibration is confirmed");
    calibCmd->add_option("--yl", calibArgs.yl, "Left leg trim (all four trims are required for direct mode)");
    calibCmd->add_option("--yr", calibArgs.yr, "Right leg trim (all four trims are required for direct mode)");
    calibCmd->add_option("--rl", calibArgs.rl, "Left foot trim (all four trims are required for direct mode)");
    calibCmd->add_option("--rr", calibArgs.rr, "Right foot trim (all four trims are required for direct mode)");

    // ── move subcommand ────────────────────────────────────────
    auto *moveCmd = app.add_subcommand("move", "Move the robot for a number of gait cycles, then stop\nUse --list to see directions, speeds and syntax.");
    zowi_cli::MoveArgs moveArgs;
    moveCmd->add_option("direction", moveArgs.direction, "Movement direction: forward/fw, backward/bk, left/lf, right/rg, moonwalker-left/ml, moonwalker-right/mr (case-insensitive)");
    moveCmd->add_option("cycles", moveArgs.cycles, "Gait cycles to run (>= 1, default 1). The robot stops automatically afterwards")->default_val(1);
    moveCmd->add_option("--speed,-s", moveArgs.speed, "Movement speed: slow/s, medium/m (default), fast/f")->default_val("medium");
    moveCmd->add_option("--address,-a", moveArgs.address, "Robot Bluetooth address (overrides the paired device from the session) or USB TTY path")->default_val("");
    moveCmd->add_option("--timeout,-t", moveArgs.timeout, "Timeout waiting for connection (seconds)")->default_val(kDefaultRobotTimeout);
    moveCmd->add_option("--backend", moveArgs.backend, "Backend: 'auto' (uses the registered transport), 'bluetooth', or 'usb'")->default_val("auto");
    moveCmd->add_option("--tty", moveArgs.tty, "Serial TTY to use for USB")->default_val("");
    moveCmd->add_option("--baud", moveArgs.baud, "Serial baud rate")->default_val(115200);
    moveCmd->add_flag("--list,-l", moveArgs.list, "List available movements and exit");

    // ── gesture subcommand ─────────────────────────────────────
    auto *gestureCmd = app.add_subcommand("gesture", "Send a gesture command to the robot\nUse --list to see available gestures.");
    zowi_cli::GestureArgs gestureArgs;
    gestureCmd->add_option("gesture", gestureArgs.gesture, "Gesture name or ID (1-13)");
    gestureCmd->add_option("--address,-a", gestureArgs.address, "Robot Bluetooth address (overrides the paired device from the session) or USB TTY path")->default_val("");
    gestureCmd->add_option("--timeout,-t", gestureArgs.timeout, "Timeout waiting for connection (seconds)")->default_val(kDefaultRobotTimeout);
    gestureCmd->add_option("--backend", gestureArgs.backend, "Backend: 'auto' (uses the registered transport), 'bluetooth', or 'usb'")->default_val("auto");
    gestureCmd->add_option("--tty", gestureArgs.tty, "Serial TTY to use for USB")->default_val("");
    gestureCmd->add_option("--baud", gestureArgs.baud, "Serial baud rate")->default_val(115200);
    gestureCmd->add_flag("--list,-l", gestureArgs.list, "List available gestures and exit");

    // ── mouth subcommand ───────────────────────────────────────
    auto *mouthCmd = app.add_subcommand("mouth", "Send a mouth/LED pattern to the robot\nUse --list to see available mouths.");
    zowi_cli::MouthArgs mouthArgs;
    mouthCmd->add_option("mouth", mouthArgs.mouth, "Mouth name, ID (0-30), or raw 0/1 binary pattern (value semantics: missing digits are leading zeros, max 32 digits)");
    mouthCmd->add_option("--address,-a", mouthArgs.address, "Robot Bluetooth address (overrides the paired device from the session) or USB TTY path")->default_val("");
    mouthCmd->add_option("--timeout,-t", mouthArgs.timeout, "Timeout waiting for connection (seconds)")->default_val(kDefaultRobotTimeout);
    mouthCmd->add_option("--backend", mouthArgs.backend, "Backend: 'auto' (uses the registered transport), 'bluetooth', or 'usb'")->default_val("auto");
    mouthCmd->add_option("--tty", mouthArgs.tty, "Serial TTY to use for USB")->default_val("");
    mouthCmd->add_option("--baud", mouthArgs.baud, "Serial baud rate")->default_val(115200);
    mouthCmd->add_flag("--list,-l", mouthArgs.list, "List available mouths and exit");

    // ── sing subcommand ────────────────────────────────────────
    auto *singCmd = app.add_subcommand("sing", "Send a melody/sing command to the robot\nUse --list to see available melodies.");
    zowi_cli::SingArgs singArgs;
    singCmd->add_option("melody", singArgs.melody, "Melody name or ID (1-19)");
    singCmd->add_option("--address,-a", singArgs.address, "Robot Bluetooth address (overrides the paired device from the session) or USB TTY path")->default_val("");
    singCmd->add_option("--timeout,-t", singArgs.timeout, "Timeout waiting for connection (seconds)")->default_val(kDefaultRobotTimeout);
    singCmd->add_option("--backend", singArgs.backend, "Backend: 'auto' (uses the registered transport), 'bluetooth', or 'usb'")->default_val("auto");
    singCmd->add_option("--tty", singArgs.tty, "Serial TTY to use for USB")->default_val("");
    singCmd->add_option("--baud", singArgs.baud, "Serial baud rate")->default_val(115200);
    singCmd->add_flag("--list,-l", singArgs.list, "List available melodies and exit");

    // ── shell subcommand ──────────────────────────────────────
    auto *shellCmd = app.add_subcommand("shell", "Persistent-connection command shell\nConnects once, then reads commands from stdin (REPL when interactive, batch when piped):\nmove <dir> [cycles] [speed] | gesture <name|id> | mouth <name|id|0/1> | sing <name|id> | stop | status | help | quit.");
    zowi_cli::ShellArgs shellArgs;
    shellCmd->add_option("--address,-a", shellArgs.address, "Robot Bluetooth address (overrides the paired device from the session) or USB TTY path")->default_val("");
    shellCmd->add_option("--timeout,-t", shellArgs.timeout, "Timeout waiting for connection (seconds)")->default_val(kDefaultRobotTimeout);
    shellCmd->add_option("--backend", shellArgs.backend, "Backend: 'auto' (uses the registered transport), 'bluetooth', or 'usb'")->default_val("auto");
    shellCmd->add_option("--tty", shellArgs.tty, "Serial TTY to use for USB (e.g. /dev/ttyUSB0)")->default_val("");
    shellCmd->add_option("--baud", shellArgs.baud, "Serial baud rate (control firmware uses 115200; 57600 is only for the USB bootloader/flashing)")->default_val(115200);

    CLI11_PARSE(app, argc, argv);

    // Direct mode only when at least one trim option was explicitly given.
    calibArgs.direct = calibCmd->count("--yl") || calibCmd->count("--yr")
                       || calibCmd->count("--rl") || calibCmd->count("--rr");

    // ── Logging setup ────────────────────────────────────────────
    zowi_cli::loadLogLevel();
    zowi_cli::installLogHandler();

    // ── Dispatch ──────────────────────────────────────────────────
    if (*sessionCmd)    return zowi_cli::runSession(sessionArgs);
    if (*rankingCmd)    return zowi_cli::runRanking(rankingArgs);
    if (*achCmd)        return zowi_cli::runAchievements(achArgs);
    if (*projCmd)       return zowi_cli::runProjects(projArgs);
    if (*translateCmd)  return zowi_cli::runTranslate(translateArgs);
    if (*configCmd)     return zowi_cli::runConfig(configArgs);
    if (*logsCmd)       return zowi_cli::runLogs(logsArgs);
    if (*doctorCmd)     return zowi_cli::runDoctor(argc, argv, doctorArgs);
    if (*versionCmd)    return zowi_cli::runVersion(argc, argv, versionArgs);
    if (*supportCmd)    return zowi_cli::runSupportBundle(supportArgs);
    if (*portsCmd)      return zowi_cli::runPorts();
    if (*scanCmd)       return zowi_cli::runScan(argc, argv, scanArgs);
    if (*connectCmd)    return zowi_cli::runConnect(argc, argv, connectArgs);
    if (*renameCmd)     return zowi_cli::runRename(argc, argv, renameArgs);
    if (*restoreCmd)    return zowi_cli::runFirmware(argc, argv, restoreArgs, "Factory firmware restore");
    if (*alarmCmd)      return zowi_cli::runFirmware(argc, argv, alarmArgs, "Alarm firmware installation");
    if (*adivinawiCmd)  return zowi_cli::runFirmware(argc, argv, adivinawiArgs, "Adivinawi firmware installation");
    if (*disconnectCmd) return zowi_cli::runDisconnect(argc, argv);
    if (*statusCmd)     return zowi_cli::runStatus(argc, argv, statusArgs);
    if (*controlCmd)    return zowi_cli::runControl(argc, argv, controlArgs);
    if (*calibCmd)      return zowi_cli::runCalibrate(argc, argv, calibArgs);
    if (*moveCmd)       return zowi_cli::runMove(argc, argv, moveArgs);
    if (*gestureCmd)    return zowi_cli::runGesture(argc, argv, gestureArgs);
    if (*mouthCmd)      return zowi_cli::runMouth(argc, argv, mouthArgs);
    if (*singCmd)       return zowi_cli::runSing(argc, argv, singArgs);
    if (*shellCmd)      return zowi_cli::runShell(argc, argv, shellArgs);

    std::cout << app.help() << std::endl;
    return 0;
}
