// zowi::ConnectionController with fakes and a virtual clock: the orchestration that the
// GUI's RobotController delegates to (and the Android app uses through JNI).

#include <cassert>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <zowi/connection_controller.h>

#include "fakes.h"

using namespace zowi;

namespace {

// Platform services: backends are fakes, posted tasks wait in a queue until run().
class FakePlatform : public ConnectionPlatform {
public:
    void post(std::function<void()> task) override { queue.push_back(std::move(task)); }
    void run() {
        while (!queue.empty()) {
            auto batch = std::move(queue);
            queue.clear();
            for (auto &task : batch) task();
        }
    }
    std::unique_ptr<BluetoothApi> createBluetoothBackend() override {
        auto b = std::make_unique<FakeBackend>();
        bluetooth.push_back(b.get());
        return b;
    }
    std::unique_ptr<BluetoothApi> createSerialBackend(int baud, int bootDelayMs) override {
        auto b = std::make_unique<FakeBackend>();
        serial.push_back(b.get());
        lastSerialBaud = baud;
        lastBootDelay = bootDelayMs;
        return b;
    }
    std::unique_ptr<BluetoothApi> createProbeBackend(int) override {
        auto b = std::make_unique<FakeBackend>();
        probes.push_back(b.get());
        return b;
    }
    bool hasSerial() const override { return true; }
    std::vector<std::string> listSerialPorts() override { return ports; }
    bool bluetoothAdapterAvailable() override { return adapter; }
    void setBootloaderLink(BluetoothApi &, int) override { ++bootloaderLinks; }
    void setRunningBaud(BluetoothApi &, int) override { ++runningBauds; }
    void pulseReset(BluetoothApi &) override { ++resets; }
    void pumpEvents() override {}

    std::vector<std::function<void()>> queue;
    std::vector<FakeBackend *> bluetooth, serial, probes;   // the newest is the live one
    std::vector<std::string> ports;
    bool adapter = true;
    int lastSerialBaud = 0, lastBootDelay = 0;
    int bootloaderLinks = 0, runningBauds = 0, resets = 0;
};

class MemoryStore : public RegistrationStore {
public:
    std::string get(const std::string &key, const std::string &fallback) const override {
        const auto it = values.find(key);
        return it == values.end() ? fallback : it->second;
    }
    void set(const std::string &key, const std::string &value) override { values[key] = value; }
    std::map<std::string, std::string> values;
};

class Recorder : public ConnectionListener {
public:
    void onConnectedChanged(bool c) override {
        (c ? connectedUp : connectedDown)++;
        // Like a screen that saves the address as soon as the link is up (TB22).
        if (c && cc) {
            addressesOnConnect.push_back(cc->deviceAddress());
            if (saveAddressTo) saveAddressTo->values[RegistrationStore::kAddress] = cc->deviceAddress();
        }
    }
    const ConnectionController *cc = nullptr;
    MemoryStore *saveAddressTo = nullptr;
    std::vector<std::string> addressesOnConnect;
    void onSituationChanged() override { ++situationChanges; }
    void onLowBattery(int level) override { lowBattery.push_back(level); }
    void onDataReceived(const std::string &data) override { data_.push_back(data); }
    void onError(ConnectionError code, const std::string &) override { errors.push_back(code); }
    void onUsbIdentityMismatch() override { ++identityMismatches; }
    void onRestoreStarted() override { ++restoreStarted; }
    void onRestoringChanged() override { ++restoringChanges; }
    void onRestoreFinished(bool success, RestoreResult result, const std::string &) override {
        finished.push_back({success, result});
    }
    int connectedUp = 0, connectedDown = 0, situationChanges = 0, identityMismatches = 0;
    int restoreStarted = 0, restoringChanges = 0;
    std::vector<int> lowBattery;
    std::vector<std::string> data_;
    std::vector<ConnectionError> errors;
    std::vector<std::pair<bool, RestoreResult>> finished;
};

struct Fixture {
    FakeScheduler scheduler;
    FakePlatform platform;
    MemoryStore store;
    Recorder events;
    ConnectionConfig config;
    std::unique_ptr<ConnectionController> cc;

    void registerZowi(const std::string &address, const std::string &transport, const std::string &name = "Zowi") {
        store.values[RegistrationStore::kAddress] = address;
        store.values[RegistrationStore::kTransport] = transport;
        store.values[RegistrationStore::kName] = name;
    }
    void start() {
        cc = std::make_unique<ConnectionController>(scheduler, platform, store, config);
        cc->setListener(&events);
        cc->start();
        cc->finishStartup(platform.adapter);
    }
    FakeBackend &bt() { return *platform.bluetooth.back(); }
    FakeBackend &usb() { return *platform.serial.back(); }
    void poll() { scheduler.advance(config.pollIntervalMs); platform.run(); }
};

} // namespace

static void testConnectAndDisconnect() {
    std::cout << "test_connect_and_disconnect: " << std::flush;
    Fixture f;
    f.registerZowi("AA:BB:CC:DD:EE:FF", "bt");
    f.start();
    assert(f.cc->situation() == Situation::Disconnected);

    f.cc->connectToDevice("AA:BB:CC:DD:EE:FF");
    assert(f.cc->connecting());
    assert(f.cc->situation() == Situation::Connecting);
    assert(f.bt().connectedTo == "AA:BB:CC:DD:EE:FF");

    f.bt().emitConnected(true);
    assert(f.cc->connecting());                   // queued: nothing happens until the host runs it
    f.platform.run();
    assert(f.cc->connected() && !f.cc->connecting());
    assert(f.cc->situation() == Situation::Connected);
    assert(f.events.connectedUp == 1);
    assert(!f.bt().sent.empty());                 // the first identity request went out

    f.bt().inject("&&E Rebecowi%%&&I ZOWI_v2%%&&B 85.0%%");
    f.platform.run();
    assert(f.cc->deviceName() == "Rebecowi" && f.cc->appId() == "ZOWI_v2" && f.cc->battery() == 85);
    assert(f.store.values[RegistrationStore::kAppId] == "ZOWI_v2");   // remembered

    f.bt().emitConnected(false);
    f.platform.run();
    assert(f.cc->situation() == Situation::Disconnected);
    assert(f.cc->deviceName().empty() && f.cc->battery() == -1);
    std::cout << "OK" << std::endl;
}

// TB22: after a Bluetooth drop the address is put back before the listeners hear
// about the new connection, so one that saves it right away keeps the registration.
static void testBluetoothReconnectKeepsAddress() {
    std::cout << "test_bluetooth_reconnect_keeps_address: " << std::flush;
    Fixture f;
    f.registerZowi("AA:BB:CC:DD:EE:FF", "bt");
    f.start();
    f.events.cc = f.cc.get();
    f.events.saveAddressTo = &f.store;
    f.cc->connectToDevice("AA:BB:CC:DD:EE:FF");
    f.bt().emitConnected(true);
    f.platform.run();
    f.bt().emitConnected(false);                  // the robot is switched off
    f.platform.run();
    assert(f.cc->deviceAddress().empty());
    f.bt().emitConnected(true);                   // the backend reconnects by itself
    f.platform.run();
    assert(f.events.addressesOnConnect.size() == 2);
    assert(f.events.addressesOnConnect[1] == "AA:BB:CC:DD:EE:FF");
    assert(f.store.values[RegistrationStore::kAddress] == "AA:BB:CC:DD:EE:FF");
    assert(f.cc->deviceAddress() == "AA:BB:CC:DD:EE:FF");
    std::cout << "OK" << std::endl;
}

static void testTimeoutToDemoAndSilentReconnect() {
    std::cout << "test_timeout_to_demo_and_silent_reconnect: " << std::flush;
    Fixture f;
    f.registerZowi("AA:BB:CC:DD:EE:FF", "bt");
    f.start();
    f.cc->connectToDevice("AA:BB:CC:DD:EE:FF");
    const int attempts = f.bt().connectCalls;

    f.scheduler.advance(f.config.connectTimeoutMs);
    f.platform.run();
    assert(!f.cc->connecting());
    assert(f.cc->situation() == Situation::Demo);   // the attempt timed out
    assert(f.bt().disconnectCalls >= 1);            // the Bluetooth attempt was cancelled

    // While in Demo the saved address is retried silently on each poll.
    f.poll();
    assert(f.bt().connectCalls > attempts);
    assert(!f.cc->connecting() && f.cc->situation() == Situation::Demo);
    // A silent retry that fails is not reported to the UI.
    f.bt().emitError("host is down");
    f.platform.run();
    assert(f.events.errors.empty());

    // The robot answers: the normal flow resumes.
    f.bt().emitConnected(true);
    f.platform.run();
    assert(f.cc->situation() == Situation::Connected);
    std::cout << "OK" << std::endl;
}

static void testUsbHotplugAndIdentity() {
    std::cout << "test_usb_hotplug_and_identity: " << std::flush;
    Fixture f;
    f.platform.adapter = false;
    f.registerZowi("/dev/ttyACM0", "usb", "Zowi");
    f.start();
    assert(f.cc->situation() == Situation::TransportLost);   // registered to USB, no port

    // Plug the cable: the registered port appears and the serial backend is chosen.
    f.platform.ports = {"/dev/ttyACM0"};
    f.poll();
    assert(!f.platform.serial.empty());
    assert(f.cc->activeTransport() == TransportKind::Usb);
    assert(f.cc->usbZowiConfirmed());
    assert(f.cc->situation() == Situation::Disconnected);
    assert(f.platform.lastSerialBaud == f.config.usbBaud && f.platform.lastBootDelay == f.config.serialBootDelayMs);

    // Connect: the robot must prove it is the registered Zowi.
    f.cc->connectUsb();
    assert(f.usb().connectedTo == "/dev/ttyACM0");
    f.usb().emitConnected(true);
    f.platform.run();
    assert(f.cc->situation() == Situation::Connected);
    f.usb().inject("&&E Zowi%%");
    f.platform.run();
    assert(!f.cc->usbMismatch());
    assert(f.store.values[RegistrationStore::kTransport] == "usb");   // never migrated

    // Unplug while connected: the link is dropped.
    const int drops = f.usb().disconnectCalls;
    f.platform.ports = {};
    f.poll();
    assert(f.usb().disconnectCalls > drops);
    f.usb().emitConnected(false);
    f.platform.run();
    assert(f.cc->situation() == Situation::TransportLost);

    // Plug it back while idle: it reconnects by itself.
    const int attempts = f.usb().connectCalls;
    f.platform.ports = {"/dev/ttyACM0"};
    f.poll();
    assert(f.usb().connectCalls > attempts);
    std::cout << "OK" << std::endl;
}

static void testUsbIdentityMismatch() {
    std::cout << "test_usb_identity_mismatch: " << std::flush;
    Fixture f;
    f.platform.adapter = false;
    f.platform.ports = {"/dev/ttyACM0"};
    f.registerZowi("/dev/ttyACM0", "usb", "Zowi");
    f.start();
    f.cc->connectUsb();
    f.usb().emitConnected(true);
    f.platform.run();

    const int drops = f.usb().disconnectCalls;
    f.usb().inject("&&E Otherbot%%");             // another robot on the cable
    f.platform.run();
    assert(f.cc->usbMismatch() && f.cc->usbMismatchName() == "Otherbot");
    assert(f.events.identityMismatches == 1);
    assert(f.usb().disconnectCalls > drops);

    f.cc->clearUsbMismatch();
    assert(!f.cc->usbMismatch());
    std::cout << "OK" << std::endl;
}

// TB23: registering a robot by USB with no Zowi registered. The wizard saves the address
// as soon as it hears of the link (before the robot has said its name): that must not
// start the identity check against the default name and call the robot "another one".
static void testUsbRegistrationIsNotAMismatch() {
    std::cout << "test_usb_registration_is_not_a_mismatch: " << std::flush;
    Fixture f;
    f.platform.adapter = false;
    f.platform.ports = {"/dev/ttyACM0"};
    f.start();
    f.events.cc = f.cc.get();
    f.events.saveAddressTo = &f.store;
    f.cc->connectUsb("/dev/ttyACM0");
    f.usb().emitConnected(true);
    f.platform.run();
    assert(f.store.values[RegistrationStore::kAddress] == "/dev/ttyACM0");   // registered now

    f.usb().inject("&&E Zowiwin%%");
    f.platform.run();
    assert(!f.cc->usbMismatch());
    assert(f.events.identityMismatches == 0);
    std::cout << "OK" << std::endl;
}

// TB23: a registration left half done (address and transport saved, no name): there is
// no name to compare with, so the robot is not "another one" (it answered "#").
static void testUsbRegistrationWithoutNameIsNotAMismatch() {
    std::cout << "test_usb_registration_without_name_is_not_a_mismatch: " << std::flush;
    Fixture f;
    f.platform.adapter = false;
    f.platform.ports = {"/dev/ttyACM0"};
    f.store.values[RegistrationStore::kAddress] = "/dev/ttyACM0";
    f.store.values[RegistrationStore::kTransport] = "usb";
    f.start();
    f.cc->connectUsb("/dev/ttyACM0");
    f.usb().emitConnected(true);
    f.platform.run();

    f.usb().inject("&&E #%%");
    f.platform.run();
    assert(!f.cc->usbMismatch());
    assert(f.events.identityMismatches == 0);
    std::cout << "OK" << std::endl;
}

static void testLowBatteryOnce() {
    std::cout << "test_low_battery_once: " << std::flush;
    Fixture f;
    f.registerZowi("AA:BB:CC:DD:EE:FF", "bt");
    f.start();
    f.cc->connectToDevice("AA:BB:CC:DD:EE:FF");
    f.bt().emitConnected(true);
    f.platform.run();

    f.bt().inject("&&B 30.0%%");
    f.platform.run();
    f.bt().inject("&&B 29.0%%");
    f.platform.run();
    assert(f.events.lowBattery.size() == 1 && f.events.lowBattery[0] == 30);
    assert(f.cc->batteryLow());
    std::cout << "OK" << std::endl;
}

static void testPauseDuringFirmware() {
    std::cout << "test_pause_during_firmware: " << std::flush;
    Fixture f;
    f.registerZowi("AA:BB:CC:DD:EE:FF", "bt");
    f.start();
    f.cc->connectToDevice("AA:BB:CC:DD:EE:FF");
    f.bt().emitConnected(true);
    f.platform.run();
    f.bt().inject("&&B 80.0%%");
    f.platform.run();

    assert(f.cc->checkRestore("firmware.hex") == RestoreCheck::Ok);
    f.cc->startRestore("/nonexistent/firmware.hex", true);
    assert(f.cc->restoring() && f.events.restoreStarted == 1);

    // While the installer owns the line, the identity poll sends nothing and the robot's
    // bytes do not reach the link (the battery stays at its last value).
    const std::size_t sentBefore = f.bt().sent.size();
    f.scheduler.advance(1500);
    f.platform.run();
    assert(f.bt().sent.size() == sentBefore);
    f.bt().inject("&&B 10.0%%");
    f.platform.run();
    assert(f.cc->battery() == 80 && f.events.lowBattery.empty());
    assert(!f.events.data_.empty());              // the UI still sees the raw data

    // A second restore is refused while this one runs.
    assert(f.cc->checkRestore("firmware.hex") == RestoreCheck::AlreadyRunning);

    // The link never comes back here, so the sequence gives up and reports a failure.
    for (int i = 0; i < 40 && f.events.finished.empty(); ++i) {
        f.scheduler.advance(500);
        f.platform.run();
    }
    assert(f.events.finished.size() == 1 && !f.events.finished[0].first);
    assert(!f.cc->restoring());
    std::cout << "OK" << std::endl;
}

static void testLinkLostWhileAskingAboutBattery() {
    std::cout << "test_link_lost_while_asking_about_battery: " << std::flush;
    Fixture f;
    f.registerZowi("AA:BB:CC:DD:EE:FF", "bt");
    f.start();
    f.cc->connectToDevice("AA:BB:CC:DD:EE:FF");
    f.bt().emitConnected(true);
    f.platform.run();
    f.bt().inject("&&B 10.0%%");
    f.platform.run();

    f.cc->startRestore("/nonexistent/firmware.hex", false);
    f.scheduler.advance(100);
    f.platform.run();
    assert(f.cc->restoring() && f.cc->awaitingBatteryConfirm());   // waiting for the child's answer

    f.bt().emitConnected(false);                                    // the robot drops meanwhile
    f.platform.run();
    assert(!f.cc->restoring() && !f.cc->awaitingBatteryConfirm());
    assert(f.events.finished.size() == 1 && !f.events.finished[0].first);
    std::cout << "OK" << std::endl;
}

static void testRestoreChecksAndEarlyFailure() {
    std::cout << "test_restore_checks_and_early_failure: " << std::flush;
    Fixture f;
    f.registerZowi("AA:BB:CC:DD:EE:FF", "bt");
    f.start();
    assert(f.cc->checkRestore("") == RestoreCheck::EmptyPath);
    assert(f.cc->checkRestore("firmware.hex") == RestoreCheck::NotConnected);
    f.cc->failRestore(RestoreResult::Failed);
    assert(f.events.restoringChanges == 2);       // in and out of "restoring"
    assert(f.events.finished.size() == 1 && f.events.finished[0].second == RestoreResult::Failed);
    std::cout << "OK" << std::endl;
}

static void testStandbyAndState() {
    std::cout << "test_standby_and_state: " << std::flush;
    Fixture f;
    f.registerZowi("AA:BB:CC:DD:EE:FF", "bt");
    f.start();
    f.cc->configureStartup(false, false);          // manual start-up
    assert(f.cc->situation() == Situation::Standby);
    f.cc->setStartupConnect(true);
    assert(f.store.values[RegistrationStore::kStartupConnect] == "true");

    f.cc->connectToDevice("AA:BB:CC:DD:EE:FF");   // leaves Standby
    f.bt().emitConnected(true);
    f.platform.run();
    f.cc->userDisconnect();                        // back to Standby until asked again
    f.bt().emitConnected(false);
    f.platform.run();
    assert(f.cc->situation() == Situation::Standby);

    const auto state = nlohmann::json::parse(f.cc->stateJson());
    assert(state["situation"] == "Standby");
    assert(state["transportPreference"] == "auto");
    assert(state.contains("battery") && state.contains("usbMismatch") && state.contains("restoring"));
    assert(f.cc->state().startupConnect);
    std::cout << "OK" << std::endl;
}

static void testControllerGoneBeforeQueuedCallback() {
    std::cout << "test_controller_gone_before_queued_callback: " << std::flush;
    Fixture f;
    f.registerZowi("AA:BB:CC:DD:EE:FF", "bt");
    f.start();
    f.cc->connectToDevice("AA:BB:CC:DD:EE:FF");
    FakeBackend &backend = f.bt();
    backend.emitConnected(true);   // queued...
    // ...but the backend (owned by the controller) and the controller go away first.
    std::vector<std::function<void()>> pending = std::move(f.platform.queue);
    f.platform.queue.clear();
    f.cc.reset();
    for (auto &task : pending) task();             // must do nothing
    std::cout << "OK" << std::endl;
}

static void testStateJsonWithInvalidUtf8() {
    std::cout << "test_state_json_with_invalid_utf8: " << std::flush;
    Fixture f;
    f.registerZowi("AA:BB:CC:DD:EE:FF", "bt");
    f.start();
    f.cc->connectToDevice("AA:BB:CC:DD:EE:FF");
    f.bt().emitConnected(true);
    f.platform.run();
    f.bt().inject(std::string("&&E Zo\xffwi%%"));   // a name byte that is not UTF-8
    f.platform.run();
    const auto state = nlohmann::json::parse(f.cc->stateJson());   // must not throw
    assert(state["deviceName"] == "Zo\xEF\xBF\xBDwi");             // U+FFFD in its place
    std::cout << "OK" << std::endl;
}

int main() {
    testStateJsonWithInvalidUtf8();
    testConnectAndDisconnect();
    testBluetoothReconnectKeepsAddress();
    testTimeoutToDemoAndSilentReconnect();
    testUsbHotplugAndIdentity();
    testUsbIdentityMismatch();
    testUsbRegistrationIsNotAMismatch();
    testUsbRegistrationWithoutNameIsNotAMismatch();
    testLowBatteryOnce();
    testPauseDuringFirmware();
    testLinkLostWhileAskingAboutBattery();
    testRestoreChecksAndEarlyFailure();
    testStandbyAndState();
    testControllerGoneBeforeQueuedCallback();
    std::cout << "\nAll connection controller tests passed!" << std::endl;
    return 0;
}
