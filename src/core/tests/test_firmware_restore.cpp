#include <cassert>
#include <string>
#include <vector>

#include <zowi/firmware_restore.h>

#include "fakes.h"

using namespace zowi;

// Records every action the sequence asks for, with the virtual time it happened.
struct Host {
    FakeScheduler clock;
    std::vector<std::string> log;
    float battery = -1.0f;
    float threshold = 50.0f;
    bool simulateLow = false;
    bool connected = true;        // link state seen by isConnected()
    bool openOk = true;           // result of connect()
    bool uploadOk = true;
    bool connectBringsLinkUp = true;   // connect() makes isConnected() true
    int linkUpAfterMs = 0;             // BT: link comes back this long after connect()
    std::int64_t connectedAt = -1;
    std::vector<float> lowReports;
    std::vector<int> progress;
    std::vector<bool> results;
    int interrupted = 0;               // times the robot was left mid-sequence
    std::unique_ptr<FirmwareRestore> restore;

    void note(const std::string &s) { log.push_back(s); }
    bool linkUp() const {
        if (!connected) return false;
        return connectedAt < 0 || clock.nowMs() >= connectedAt;
    }

    Host() {
        FirmwareRestore::Env e;
        e.batteryLevel = [this]() { return battery; };
        e.isLowBattery = [this](float l) { return l >= 0.0f && l < threshold; };
        e.simulateLowBattery = [this]() { return simulateLow; };
        e.armInstaller = [this]() { note("arm"); };
        e.releaseInstaller = [this]() { note("release"); };
        e.disconnect = [this]() { note("disconnect"); connected = false; connectedAt = -1; };
        e.setAutoReconnect = [this](bool on, int ms) { note(std::string("autoReconnect=") + (on ? "on" : "off") + ":" + std::to_string(ms)); };
        e.connect = [this](const std::string &t) {
            note("connect " + t);
            if (!openOk) return false;
            if (connectBringsLinkUp) {
                connected = true;
                connectedAt = clock.nowMs() + linkUpAfterMs;
            }
            return true;
        };
        e.isConnected = [this]() { return linkUp(); };
        e.setBootloaderLink = [this]() { note("bootloaderLink"); };
        e.setRunningBaud = [this]() { note("runningBaud"); };
        e.pulseReset = [this]() { note("pulseReset"); };
        e.upload = [this](const std::function<void(int, std::size_t, std::size_t)> &p) {
            note("upload");
            p(50, 5, 10);
            p(100, 10, 10);
            return uploadOk;
        };
        e.reconnectRunning = [this](const std::string &t) { note("reconnectRunning " + t); };
        restore = std::make_unique<FirmwareRestore>(clock, e);
    }

    bool start(bool usb, const std::string &target = "TARGET") {
        FirmwareRestore::Callbacks cb;
        cb.batteryLow = [this](float l) { lowReports.push_back(l); };
        cb.progress = [this](int p, std::size_t, std::size_t) { progress.push_back(p); };
        cb.finished = [this](bool ok) { results.push_back(ok); };
        cb.interrupted = [this]() { interrupted++; };
        return restore->start(target, usb, cb);
    }
    bool has(const std::string &s) const {
        for (auto &l : log) if (l == s) return true;
        return false;
    }
    int index(const std::string &s) const {
        for (size_t i = 0; i < log.size(); ++i) if (log[i] == s) return static_cast<int>(i);
        return -1;
    }
};

static void testBatteryOkGoesStraightToUsbUpload()
{
    Host h; h.battery = 80.0f;
    assert(h.start(true, "/dev/ttyUSB0"));
    assert(h.restore->active());
    // Arm the installer first, then the bootloader sequence in order.
    assert(h.index("arm") == 0);
    assert(h.index("disconnect") < h.index("bootloaderLink"));
    assert(h.index("bootloaderLink") < h.index("connect /dev/ttyUSB0"));
    assert(h.index("connect /dev/ttyUSB0") < h.index("pulseReset"));
    assert(!h.has("upload"));            // waits 300 ms for the bootloader first
    h.clock.advance(299);
    assert(!h.has("upload"));
    h.clock.advance(1);
    assert(h.has("upload"));
    assert(h.progress == (std::vector<int>{50, 100}));
    // Back to the running firmware.
    assert(h.index("upload") < h.index("runningBaud"));
    assert(h.index("runningBaud") < h.index("reconnectRunning /dev/ttyUSB0"));
    assert(h.results == std::vector<bool>{true});
    assert(!h.restore->active());
    assert(!h.has("release"));
}

static void testBatteryIsWaitedForUpTo2Seconds()
{
    Host h;                               // battery unknown (-1)
    h.start(false);
    h.clock.advance(1900);
    assert(!h.has("arm"));                // still waiting for a level
    h.clock.advance(150);                 // 2 s over: proceeds with an unknown level
    assert(h.has("arm"));
    assert(h.lowReports.empty());
}

static void testBatteryArrivingLateIsUsed()
{
    Host h;
    h.start(false);
    h.clock.advance(500);
    h.battery = 30.0f;                    // the robot answers &&B
    h.clock.advance(50);
    assert(h.lowReports == std::vector<float>{30.0f});
    assert(!h.has("arm"));
    assert(h.restore->awaitingConfirm());
}

static void testLowBatteryAsksAndCancelAborts()
{
    Host h; h.battery = 30.0f;
    h.start(true);
    assert(h.lowReports == std::vector<float>{30.0f});
    assert(h.restore->awaitingConfirm() && h.restore->active());
    assert(h.log.empty());                // the robot is untouched
    h.clock.advance(60000);               // no timeout: it waits for the user
    assert(h.log.empty() && h.results.empty());
    h.restore->confirmBattery(false);
    assert(h.results == std::vector<bool>{false});
    assert(h.log.empty());                // never armed, never touched
    assert(!h.restore->active() && !h.restore->awaitingConfirm());
}

static void testLowBatteryConfirmContinues()
{
    Host h; h.battery = 30.0f;
    h.start(true);
    h.restore->confirmBattery(true);
    h.clock.advance(300);
    assert(h.has("upload"));
    assert(h.results == std::vector<bool>{true});
    h.restore->confirmBattery(true);      // late answer is ignored
    assert(h.results.size() == 1);
}

static void testSimulatedLowBattery()
{
    Host h; h.battery = 90.0f; h.simulateLow = true;
    h.start(true);
    assert(h.lowReports == std::vector<float>{FirmwareRestore::kSimulatedLevel});
}

static void testUsbPortThatDoesNotOpenFails()
{
    Host h; h.battery = 90.0f; h.openOk = false;
    h.start(true);
    assert(!h.has("pulseReset"));
    h.clock.advance(300);
    assert(!h.has("upload"));
    assert(h.has("release"));             // installer released
    assert(h.results == std::vector<bool>{false});
    assert(!h.has("reconnectRunning TARGET"));
}

static void testBluetoothSequenceAndTimings()
{
    Host h; h.battery = 90.0f;
    h.start(false, "AA:BB");
    assert(h.index("arm") == 0);
    assert(h.index("autoReconnect=off:0") >= 0 && h.index("disconnect") >= 0);
    assert(!h.has("connect AA:BB"));      // waits 800 ms for BlueZ to release RFCOMM
    h.clock.advance(799);
    assert(!h.has("connect AA:BB"));
    h.clock.advance(1);
    assert(h.index("autoReconnect=on:100") >= 0 && h.has("connect AA:BB"));
    assert(!h.has("upload"));             // 300 ms settle once the link is up
    h.clock.advance(299);
    assert(!h.has("upload"));
    h.clock.advance(100);
    assert(h.has("upload"));
    assert(h.results == std::vector<bool>{true});
    // Bluetooth does not touch the baud rate or reconnect by hand.
    assert(!h.has("bootloaderLink") && !h.has("runningBaud") && !h.has("pulseReset"));
    assert(!h.has("reconnectRunning AA:BB"));
}

static void testBluetoothLinkThatComesBackLate()
{
    Host h; h.battery = 90.0f; h.linkUpAfterMs = 4000;   // robot reboots
    h.start(false, "AA:BB");
    h.clock.advance(800 + 3000);
    assert(!h.has("upload"));
    h.clock.advance(1500);
    assert(h.has("upload"));
    assert(h.results == std::vector<bool>{true});
}

static void testBluetoothNeverComesBackTimesOutAfter10s()
{
    Host h; h.battery = 90.0f; h.connectBringsLinkUp = false;
    h.start(false, "AA:BB");
    h.clock.advance(800 + 9900);
    assert(h.results.empty());
    h.clock.advance(200);
    assert(h.results == std::vector<bool>{false});
    assert(h.has("release") && !h.has("upload"));
}

static void testBluetoothLinkDroppingDuringSettleKeepsWaiting()
{
    Host h; h.battery = 90.0f;
    h.start(false, "AA:BB");
    h.clock.advance(800);                 // connect() issued, link up
    h.clock.advance(100);
    h.connected = false;                  // drops inside the 300 ms settle
    h.clock.advance(250);
    assert(!h.has("upload"));
    h.connected = true; h.connectedAt = -1;   // the backend reconnects
    h.clock.advance(1000);
    assert(h.has("upload"));
}

static void testFailedUploadStillReturnsToRunningFirmware()
{
    Host h; h.battery = 90.0f; h.uploadOk = false;
    h.start(true, "/dev/ttyUSB0");
    h.clock.advance(300);
    assert(h.has("runningBaud") && h.has("reconnectRunning /dev/ttyUSB0"));
    assert(h.results == std::vector<bool>{false});
}

static void testFailedUploadIsInterrupted()
{
    Host h; h.battery = 90.0f; h.uploadOk = false;
    h.start(true, "/dev/ttyUSB0");
    h.clock.advance(300);
    assert(h.interrupted == 1 && h.results == std::vector<bool>{false});
}

static void testBootloaderNotReachedIsInterrupted()
{
    Host h; h.battery = 90.0f; h.openOk = false;
    h.start(true, "/dev/ttyUSB0");
    h.clock.advance(300);
    assert(h.interrupted == 1 && h.results == std::vector<bool>{false});
}

static void testDeclinedBatteryIsNotInterrupted()
{
    Host h; h.battery = 30.0f;
    h.start(true);
    h.restore->confirmBattery(false);
    assert(h.interrupted == 0 && h.results == std::vector<bool>{false});
}

static void testSuccessIsNotInterrupted()
{
    Host h; h.battery = 90.0f;
    h.start(true, "/dev/ttyUSB0");
    h.clock.advance(300);
    assert(h.interrupted == 0 && h.results == std::vector<bool>{true});
}

static void testOnlyOneRestoreAtATime()
{
    Host h; h.battery = 30.0f;
    assert(h.start(true));
    assert(!h.start(true));
    h.restore->confirmBattery(false);
    assert(h.start(true));                // free again afterwards
}

static void testAcknowledgedBatteryGoesStraightToTheBootloader()
{
    // The Settings confirmation already warned about the low battery: no wait for
    // the level and no second question.
    Host h; h.battery = 30.0f;
    FirmwareRestore::Callbacks cb;
    cb.batteryLow = [&](float l) { h.lowReports.push_back(l); };
    cb.finished = [&](bool ok) { h.results.push_back(ok); };
    assert(h.restore->start("/dev/ttyUSB0", true, cb, true));
    assert(h.lowReports.empty());
    assert(h.index("arm") == 0);            // armed right away, no 2 s wait
    h.clock.advance(300);
    assert(h.has("upload"));
    assert(h.results == std::vector<bool>{true});

    // Without the acknowledgement the same low battery still asks.
    Host h2; h2.battery = 30.0f;
    assert(h2.start(true));
    assert(h2.lowReports == std::vector<float>{30.0f} && !h2.has("arm"));
}

static void testCancelIsSilent()
{
    Host h; h.battery = 90.0f;
    h.start(false);
    h.restore->cancel();
    h.clock.advance(60000);
    assert(h.results.empty() && !h.restore->active());
    assert(!h.has("upload"));
}

int main()
{
    testBatteryOkGoesStraightToUsbUpload();
    testBatteryIsWaitedForUpTo2Seconds();
    testBatteryArrivingLateIsUsed();
    testLowBatteryAsksAndCancelAborts();
    testLowBatteryConfirmContinues();
    testSimulatedLowBattery();
    testUsbPortThatDoesNotOpenFails();
    testBluetoothSequenceAndTimings();
    testBluetoothLinkThatComesBackLate();
    testBluetoothNeverComesBackTimesOutAfter10s();
    testBluetoothLinkDroppingDuringSettleKeepsWaiting();
    testFailedUploadStillReturnsToRunningFirmware();
    testOnlyOneRestoreAtATime();
    testAcknowledgedBatteryGoesStraightToTheBootloader();
    testCancelIsSilent();
    testFailedUploadIsInterrupted();
    testBootloaderNotReachedIsInterrupted();
    testDeclinedBatteryIsNotInterrupted();
    testSuccessIsNotInterrupted();
    return 0;
}
