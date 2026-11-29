#include <cassert>
#include <map>
#include <string>
#include <vector>

#include <zowi/robot_link.h>
#include <zowi/transport_constants.h>

using namespace zowi;

// Virtual clock: timers fire only when the test advances time.
class FakeScheduler : public Scheduler {
public:
    std::int64_t nowMs() const override { return m_now; }
    TimerId schedule(int delayMs, Callback cb) override {
        const TimerId id = ++m_next;
        m_timers[id] = {m_now + delayMs, std::move(cb)};
        return id;
    }
    void cancel(TimerId id) override { m_timers.erase(id); }
    void advance(int ms) {
        const std::int64_t target = m_now + ms;
        for (;;) {
            TimerId best = 0;
            std::int64_t when = target + 1;
            for (auto &[id, t] : m_timers)
                if (t.first <= target && t.first < when) { best = id; when = t.first; }
            if (!best) break;
            auto cb = std::move(m_timers[best].second);
            m_timers.erase(best);
            m_now = when;
            cb();
        }
        m_now = target;
    }
    size_t pending() const { return m_timers.size(); }
private:
    std::int64_t m_now = 0;
    TimerId m_next = 0;
    std::map<TimerId, std::pair<std::int64_t, Callback>> m_timers;
};

// Records what is sent; the test injects data and connection changes.
class FakeBackend : public BluetoothApi {
public:
    bool init() override { return true; }
    void startDiscovery() override {}
    void stopDiscovery() override {}
    bool connect(const std::string &) override { return true; }
    void disconnect() override { connected = false; }
    bool send(const std::string &d) override { sent.push_back(d); return true; }
    bool isConnected() const override { return connected; }
    std::string lastError() const override { return {}; }
    void setAutoReconnect(bool, int) override {}
    void unpair(const std::string &) override {}
    bool connected = false;
    std::vector<std::string> sent;
};

struct Fixture {
    FakeScheduler clock;
    FakeBackend backend;
    RobotLink link{clock, 50.0f};
    int nameChanges = 0, appIdChanges = 0, batteryChanges = 0, acks = 0, finals = 0;
    std::vector<int> lowBattery;
    std::vector<bool> identity;
    bool paused = false;

    Fixture() {
        link.setBackend(&backend);
        link.setPausePredicate([this]() { return paused; });
        RobotLink::Callbacks cb;
        cb.nameChanged = [this]() { ++nameChanges; };
        cb.appIdChanged = [this]() { ++appIdChanges; };
        cb.batteryChanged = [this]() { ++batteryChanges; };
        cb.lowBatteryDetected = [this](int l) { lowBattery.push_back(l); };
        cb.softwareAck = [this]() { ++acks; };
        cb.finalAck = [this]() { ++finals; };
        cb.identityChecked = [this](bool m) { identity.push_back(m); };
        link.setCallbacks(cb);
    }
    void connect(std::optional<std::string> verify = std::nullopt) {
        backend.connected = true;
        link.onConnected(verify);
    }
};

static void testNotConnectedSendsNothing()
{
    Fixture f;
    f.link.requestData();
    assert(f.backend.sent.empty());
}

static void testConnectRequestsIdentityAndPollsEvery1200()
{
    Fixture f;
    f.connect();
    assert(f.backend.sent.size() == 3);   // name, program id, battery
    f.clock.advance(kIdentityPollMs - 1);
    assert(f.backend.sent.size() == 3);
    f.clock.advance(1);
    assert(f.backend.sent.size() == 6);
    f.clock.advance(kIdentityPollMs);
    assert(f.backend.sent.size() == 9);

    // Pause (calibration): no more polling until resumed.
    f.link.setPollingEnabled(false);
    assert(f.clock.pending() == 0);
    f.clock.advance(5000);
    assert(f.backend.sent.size() == 9);
    f.link.setPollingEnabled(true);
    f.clock.advance(kIdentityPollMs);
    assert(f.backend.sent.size() == 12);

    // Disconnect stops it for good.
    f.backend.connected = false;
    f.link.onDisconnected();
    assert(f.clock.pending() == 0);
    f.clock.advance(10000);
    assert(f.backend.sent.size() == 12);
}

static void testPausedByFirmwareUpload()
{
    Fixture f;
    f.connect();
    f.backend.sent.clear();
    f.paused = true;
    f.clock.advance(kIdentityPollMs);
    assert(f.backend.sent.empty());       // tick skipped while paused
    f.paused = false;
    f.clock.advance(kIdentityPollMs);
    assert(f.backend.sent.size() == 3);   // and it keeps polling afterwards
    f.paused = true;
    f.link.setPollingEnabled(false);
    f.link.setPollingEnabled(true);       // resuming while paused does nothing
    assert(f.clock.pending() == 0);
}

static void testIdentityMessages()
{
    Fixture f;
    f.connect();
    f.link.onData("&&E Rebecowi%%&&I ZOWI_v2%%&&B 85.0%%");
    assert(f.link.name() == "Rebecowi");
    assert(f.link.appId() == "ZOWI_v2");
    assert(f.link.battery() == 85.0f);
    assert(f.nameChanges == 1 && f.appIdChanges == 1 && f.batteryChanges == 1);

    // Same values again: nothing changes, nothing is emitted.
    f.link.onData("&&E Rebecowi%%&&I ZOWI_v2%%&&B 85.0%%");
    assert(f.nameChanges == 1 && f.appIdChanges == 1 && f.batteryChanges == 1);

    // Legacy line form.
    f.link.onData("B 70.0\n");
    assert(f.link.battery() == 70.0f && f.batteryChanges == 2);
}

static void testFramesSplitInTwoChunks()
{
    Fixture f;
    f.connect();
    f.link.onData("&");
    f.link.onData("&F%%");
    assert(f.finals == 1);
    f.link.onData("&&A%%&&");
    assert(f.acks == 1);
    f.link.onData("B 60.0%%");
    assert(f.link.battery() == 60.0f);
    // Garbage without terminator does not break the next frame.
    f.link.onData("&&E Zo");
    f.link.onData("wi%%");
    assert(f.link.name() == "Zowi");
}

static void testLowBatteryWarnsOncePerDrop()
{
    Fixture f;
    f.connect();
    f.link.onData("&&B 80.0%%");
    assert(f.lowBattery.empty() && !f.link.isBatteryLow());
    f.link.onData("&&B 40.0%%");
    assert(f.lowBattery == std::vector<int>{40} && f.link.isBatteryLow());
    f.link.onData("&&B 35.0%%");
    assert(f.lowBattery.size() == 1);     // still low: silent
    f.link.onData("&&B 90.0%%");
    f.link.onData("&&B 30.0%%");
    assert(f.lowBattery.size() == 2);     // new drop: warns again

    // A disconnect re-arms it.
    f.backend.connected = false;
    f.link.onDisconnected();
    assert(f.link.battery() < 0.0f && f.link.name().empty());
    f.connect();
    f.link.onData("&&B 30.0%%");
    assert(f.lowBattery.size() == 3);
}

static void testDisconnectClearsIdentity()
{
    Fixture f;
    f.connect();
    f.link.onData("&&E Zowi%%&&I App%%&&B 75.0%%");
    f.backend.connected = false;
    f.link.onDisconnected();
    assert(f.link.name().empty() && f.link.appId().empty());
    assert(f.link.battery() < 0.0f && !f.link.connected());
    // Reconnect: the same values are news again.
    f.connect();
    f.link.onData("&&E Zowi%%&&I App%%&&B 75.0%%");
    assert(f.nameChanges == 2 && f.appIdChanges == 2 && f.batteryChanges == 2);
}

static void testUsbIdentityMatch()
{
    Fixture f;
    f.connect(std::string("Zowi"));
    assert(f.link.verifyPending());
    f.link.onData("&&E Zowi%%&&B 80.0%%");
    assert(f.identity == std::vector<bool>{true});
    assert(!f.link.verifyPending());
    assert(f.link.battery() < 0.0f);   // processing stopped right after the check
    f.link.onData("&&B 80.0%%");
    assert(f.link.battery() == 80.0f);
}

static void testUsbIdentityMismatch()
{
    Fixture f;
    f.connect(std::string("Zowi"));
    f.link.onData("&&E Other%%");
    assert(f.identity == std::vector<bool>{false});
    assert(!f.link.verifyPending());
    // The check fires only once.
    f.link.onData("&&E Other%%");
    assert(f.identity.size() == 1);
}

static void testClearsOnTimeoutKeepAppId()
{
    Fixture f;
    f.connect();
    f.link.onData("&&E Zowi%%&&I App%%&&B 75.0%%");
    f.link.clearNameAndBattery();
    assert(f.link.name().empty() && f.link.battery() < 0.0f);
    assert(f.link.appId() == "App");
    f.link.clearNameAndAppId();
    assert(f.link.appId().empty());
}

static void testSetNameLocal()
{
    Fixture f;
    assert(f.link.setName("Nuevo"));
    assert(!f.link.setName("Nuevo"));
    assert(f.link.name() == "Nuevo");
}

int main()
{
    testNotConnectedSendsNothing();
    testConnectRequestsIdentityAndPollsEvery1200();
    testPausedByFirmwareUpload();
    testIdentityMessages();
    testFramesSplitInTwoChunks();
    testLowBatteryWarnsOncePerDrop();
    testDisconnectClearsIdentity();
    testUsbIdentityMatch();
    testUsbIdentityMismatch();
    testClearsOnTimeoutKeepAppId();
    testSetNameLocal();
    return 0;
}
