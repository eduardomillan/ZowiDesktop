#include <zowi/diagnostics.h>
#include <nlohmann/json.hpp>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

using namespace zowi::diagnostics;

namespace {

// A machine where everything is fine; each test changes one fact.
Facts healthy() {
    Facts f;
    f.bluetooth.serviceRunning = true;
    f.bluetooth.adapterPresent = true;
    f.bluetooth.blocked = false;
    f.bluetooth.capNetAdmin = true;
    f.bluetooth.binaryPath = "/opt/zowi/zowi_cli";
    f.config.compiledReadable = true;
    f.config.logLevel = "info";
    f.config.lowBatteryThreshold = "50";
    f.data.files = {
        {"session", "/c/ZowiApp.json", true, true, true},
        {"ranking", "/c/ZowiRanking.json", false, false, true},
        {"achievements", "/c/ZowiAchievements.json", true, true, true},
    };
    return f;
}

const Check &find(const std::vector<Check> &checks, const std::string &id) {
    for (const auto &c : checks)
        if (c.id == id) return c;
    std::cerr << "missing check " << id << std::endl;
    assert(false);
    static Check none;
    return none;
}

} // namespace

void test_healthy_machine_is_ok() {
    std::cout << "test_healthy_machine_is_ok: " << std::flush;
    const auto checks = runChecks(healthy());
    assert(checks.size() == 12);
    for (const auto &c : checks) {
        assert(c.level == Level::Ok || c.level == Level::NotApplicable);
    }
    assert(exitCode(checks) == 0);
    std::cout << "OK" << std::endl;
}

void test_bluetooth_levels() {
    std::cout << "test_bluetooth_levels: " << std::flush;
    Facts f = healthy();
    f.bluetooth.adapterPresent = false;
    auto checks = runChecks(f);
    assert(find(checks, "bluetooth.adapter").level == Level::Fail);
    assert(exitCode(checks) == 2);

    f = healthy();
    f.bluetooth.serviceRunning = false;
    checks = runChecks(f);
    assert(find(checks, "bluetooth.adapter").level == Level::Fail);
    assert(find(checks, "bluetooth.adapter").hint == "sudo systemctl start bluetooth");

    f = healthy();
    f.bluetooth.blocked = true;
    checks = runChecks(f);
    assert(find(checks, "bluetooth.adapter").level == Level::Fail);
    assert(find(checks, "bluetooth.adapter").hint == "sudo rfkill unblock bluetooth");

    f = healthy();
    f.bluetooth.blocked = std::nullopt;       // rfkill missing: cannot tell
    checks = runChecks(f);
    assert(find(checks, "bluetooth.adapter").level == Level::Warn);
    assert(exitCode(checks) == 1);

    f = healthy();
    f.bluetooth.capNetAdmin = false;
    checks = runChecks(f);
    const auto &flash = find(checks, "bluetooth.flashing");
    assert(flash.level == Level::Warn);
    assert(flash.hint == "sudo setcap cap_net_admin+ep /opt/zowi/zowi_cli");

    f = healthy();
    f.bluetooth.capNetAdmin = std::nullopt;
    assert(find(runChecks(f), "bluetooth.flashing").level == Level::Warn);
    std::cout << "OK" << std::endl;
}

void test_usb_levels() {
    std::cout << "test_usb_levels: " << std::flush;
    Facts f = healthy();
    auto checks = runChecks(f);
    assert(find(checks, "usb.ports").level == Level::Ok);
    assert(find(checks, "usb.access").level == Level::NotApplicable);   // no port: nothing to check

    f.usb.ports = {"/dev/ttyACM0"};
    f.usb.inDialoutGroup = true;
    checks = runChecks(f);
    assert(find(checks, "usb.access").level == Level::Ok);

    f.usb.notOpenable = {"/dev/ttyACM0"};
    checks = runChecks(f);
    const auto &denied = find(checks, "usb.access");
    assert(denied.level == Level::Fail);
    assert(denied.message == "Cannot open /dev/ttyACM0");
    assert(denied.hint.find("dialout") != std::string::npos);

    f.usb.notOpenable.clear();
    f.usb.inDialoutGroup = false;
    checks = runChecks(f);
    assert(find(checks, "usb.access").level == Level::Warn);
    std::cout << "OK" << std::endl;
}

void test_config_levels() {
    std::cout << "test_config_levels: " << std::flush;
    Facts f = healthy();
    f.config.compiledReadable = false;
    auto checks = runChecks(f);
    assert(find(checks, "config.compiled").level == Level::Fail);
    assert(exitCode(checks) == 2);

    f = healthy();
    f.config.ignored = {{"ranking_enabled", "false", zowi::ConfigOrigin::User}};
    checks = runChecks(f);
    const auto &layers = find(checks, "config.layers");
    assert(layers.level == Level::Warn);
    assert(layers.message.find("ranking_enabled") != std::string::npos);
    assert(layers.hint.find("config sources") != std::string::npos);

    f = healthy();
    f.config.logLevel = "verbose";
    assert(find(runChecks(f), "config.values").level == Level::Warn);
    f.config.logLevel = "WARNING";                     // accepted, any case
    assert(find(runChecks(f), "config.values").level == Level::Ok);
    f.config.logFileLevel = "all";
    assert(find(runChecks(f), "config.values").level == Level::Warn);
    f.config.logFileLevel = "debug";
    assert(find(runChecks(f), "config.values").level == Level::Ok);
    f.config.logKeepDays = "-3";
    assert(find(runChecks(f), "config.values").level == Level::Warn);
    f.config.logKeepDays = "0";
    assert(find(runChecks(f), "config.values").level == Level::Ok);

    f = healthy();
    f.config.lowBatteryThreshold = "150";
    assert(find(runChecks(f), "config.values").level == Level::Warn);
    f.config.lowBatteryThreshold = "40x";              // trailing text is not a number
    assert(find(runChecks(f), "config.values").level == Level::Warn);
    f.config.lowBatteryThreshold = "40";
    assert(find(runChecks(f), "config.values").level == Level::Ok);
    std::cout << "OK" << std::endl;
}

void test_data_levels() {
    std::cout << "test_data_levels: " << std::flush;
    Facts f = healthy();
    f.data.files[0].validJson = false;                 // session exists but is broken
    auto checks = runChecks(f);
    assert(find(checks, "data.session").level == Level::Fail);

    f = healthy();
    f.data.files[2].writable = false;                  // achievements exists, read-only
    checks = runChecks(f);
    assert(find(checks, "data.achievements").level == Level::Fail);

    f = healthy();
    f.data.files[1].writable = false;                  // ranking missing and its folder read-only
    checks = runChecks(f);
    assert(find(checks, "data.ranking").level == Level::Warn);

    f = healthy();
    f.data.missingAssets = {"i18n/zowi_fr_FR.json"};
    checks = runChecks(f);
    assert(find(checks, "data.assets").level == Level::Warn);
    assert(find(checks, "data.assets").message.find("zowi_fr_FR") != std::string::npos);
    std::cout << "OK" << std::endl;
}

void test_robot_levels() {
    std::cout << "test_robot_levels: " << std::flush;
    Facts f = healthy();
    assert(find(runChecks(f), "robot.registered").level == Level::Ok);   // none registered is fine

    f.robot.registered = true;
    f.robot.name = "Zowi";
    f.robot.transport = "bt";
    f.robot.appId = "1234";
    f.robot.battery = 80;
    auto checks = runChecks(f);
    assert(find(checks, "robot.registered").level == Level::Ok);
    assert(find(checks, "robot.registered").message.find("80%") != std::string::npos);

    f.robot.battery = 30;
    checks = runChecks(f);
    assert(find(checks, "robot.registered").level == Level::Warn);
    assert(find(checks, "robot.registered").hint == "Charge Zowi before using it.");

    f.robot.battery = std::nullopt;
    checks = runChecks(f);
    assert(find(checks, "robot.registered").message.find("No battery") != std::string::npos);
    std::cout << "OK" << std::endl;
}

void test_exit_codes_and_helpers() {
    std::cout << "test_exit_codes_and_helpers: " << std::flush;
    std::vector<Check> ok = {{"a", "G", Level::Ok, "x", ""}, {"b", "G", Level::NotApplicable, "y", ""}};
    std::vector<Check> warn = {{"a", "G", Level::Ok, "x", ""}, {"b", "G", Level::Warn, "y", "fix"}};
    std::vector<Check> fail = {{"a", "G", Level::Warn, "x", "fix"}, {"b", "G", Level::Fail, "y", "fix"}};
    assert(exitCode(ok) == 0);
    assert(exitCode(warn) == 1);
    assert(exitCode(fail) == 2);                       // a failure wins over warnings

    assert(levelName(Level::Ok) == "ok");
    assert(levelName(Level::Warn) == "warn");
    assert(levelName(Level::Fail) == "fail");
    assert(levelName(Level::NotApplicable) == "n/a");

    assert(lowBatteryThresholdFrom("50") == 50.0);
    assert(lowBatteryThresholdFrom("100") == 100.0);
    assert(!lowBatteryThresholdFrom("0").has_value());
    assert(!lowBatteryThresholdFrom("").has_value());
    assert(!lowBatteryThresholdFrom("abc").has_value());

    assert(isKnownLogLevel("debug") && isKnownLogLevel("Error") && isKnownLogLevel("info"));
    assert(!isKnownLogLevel("verbose") && !isKnownLogLevel(""));
    std::cout << "OK" << std::endl;
}

void test_json_shape() {
    std::cout << "test_json_shape: " << std::flush;
    Facts f = healthy();
    f.bluetooth.serviceRunning = false;
    const auto checks = runChecks(f);
    const auto doc = nlohmann::json::parse(toJson(checks));
    assert(doc["schema"] == 1);
    assert(doc["exit_code"] == 2);
    assert(doc["checks"].is_array());
    assert(doc["checks"].size() == checks.size());
    const auto &first = doc["checks"][0];
    assert(first.contains("id") && first.contains("group") && first.contains("level"));
    assert(first.contains("message") && first.contains("hint"));
    bool sawFail = false;
    for (const auto &item : doc["checks"]) {
        if (item["id"] == "bluetooth.adapter") {
            assert(item["level"] == "fail");
            sawFail = true;
        }
    }
    assert(sawFail);
    std::cout << "OK" << std::endl;
}

void test_text_report() {
    std::cout << "test_text_report: " << std::flush;
    Facts f = healthy();
    f.bluetooth.capNetAdmin = false;
    const std::string text = formatText(runChecks(f));
    assert(text.find("zowi_cli doctor") == 0);
    assert(text.find("\nBluetooth\n") != std::string::npos);
    assert(text.find("[WARN]") != std::string::npos);
    assert(text.find("fix: sudo setcap cap_net_admin+ep /opt/zowi/zowi_cli") != std::string::npos);
    assert(text.find("Result: 0 failure(s), 1 warning(s). Exit code 1.") != std::string::npos);
    // Only warnings and failures get a fix line: the number of "fix:" lines is the number of them.
    std::size_t fixes = 0;
    for (std::size_t p = text.find("fix:"); p != std::string::npos; p = text.find("fix:", p + 1)) ++fixes;
    assert(fixes == 1);
    std::cout << "OK" << std::endl;
}

void test_windows_levels() {
    std::cout << "test_windows_levels: " << std::flush;
    // Windows: only the radio counts, the capability check does not apply, and the
    // ports are listed but not opened (opening one raises DTR and can reset the robot).
    Facts f = healthy();
    f.bluetooth = BluetoothFacts{};
    f.bluetooth.usesBlueZ = false;
    f.bluetooth.radioAvailable = true;
    f.bluetooth.capabilityApplies = false;
    f.usb.ports = {"COM3"};
    f.usb.portsCanBeOpenedByCheck = false;
    auto checks = runChecks(f);
    assert(find(checks, "bluetooth.adapter").level == Level::Ok);
    assert(find(checks, "bluetooth.flashing").level == Level::NotApplicable);
    assert(find(checks, "usb.access").level == Level::Ok);
    assert(find(checks, "usb.access").message.find("not opened") != std::string::npos);
    assert(exitCode(checks) == 0);

    f.bluetooth.radioAvailable = false;
    checks = runChecks(f);
    assert(find(checks, "bluetooth.adapter").level == Level::Fail);
    assert(exitCode(checks) == 2);

    f.bluetooth.radioAvailable = std::nullopt;
    checks = runChecks(f);
    assert(find(checks, "bluetooth.adapter").level == Level::Warn);
    std::cout << "OK" << std::endl;
}

void test_network_checks() {
    std::cout << "test_network_checks: " << std::flush;
    // Without --network there are no network checks at all.
    assert(runChecks(healthy()).size() == 12);

    Facts f = healthy();
    f.network = NetworkFacts{true, true, true};
    auto checks = runChecks(f);
    assert(checks.size() == 14);
    assert(find(checks, "network.github").level == Level::Ok);
    assert(find(checks, "network.edutictac").level == Level::Ok);
    assert(exitCode(checks) == 0);

    f.network = NetworkFacts{false, true, false};   // offline: a warning, not a failure
    checks = runChecks(f);
    assert(find(checks, "network.github").level == Level::Warn);
    assert(find(checks, "network.edutictac").level == Level::Warn);
    assert(exitCode(checks) == 1);

    f.network = NetworkFacts{true, false, false};   // no apt suite here (AppImage elsewhere)
    checks = runChecks(f);
    assert(find(checks, "network.edutictac").level == Level::NotApplicable);
    assert(exitCode(checks) == 0);
    std::cout << "OK" << std::endl;
}

void test_json_with_invalid_utf8() {
    std::cout << "test_json_with_invalid_utf8: " << std::flush;
    Facts f = healthy();
    f.robot.registered = true;
    f.robot.name = std::string("Zo\xffwi");   // saved from the wire, not UTF-8
    const auto doc = nlohmann::json::parse(toJson(runChecks(f)));   // must not throw
    assert(doc["checks"].is_array());
    std::cout << "OK" << std::endl;
}

int main() {
    test_json_with_invalid_utf8();
    test_healthy_machine_is_ok();
    test_bluetooth_levels();
    test_usb_levels();
    test_config_levels();
    test_data_levels();
    test_robot_levels();
    test_exit_codes_and_helpers();
    test_json_shape();
    test_text_report();
    test_windows_levels();
    test_network_checks();

    std::cout << "\nAll diagnostics tests passed!" << std::endl;
    return 0;
}
