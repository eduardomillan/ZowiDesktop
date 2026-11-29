#include <cassert>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <zowi/usb_probe.h>

#include "fakes.h"

using namespace zowi;

// A backend per port, so the test can see which ones were opened and answer on
// the right one.
struct Ports {
    std::map<std::string, FakeBackend *> opened;   // port -> live backend
    std::vector<std::string> openOrder;
    std::vector<std::string> unopenable;

    UsbProbe::BackendFactory factory() {
        return [this]() -> std::unique_ptr<BluetoothApi> {
            struct Probe : FakeBackend {
                Ports *owner;
                bool connect(const std::string &p) override {
                    for (auto &u : owner->unopenable) if (u == p) return false;
                    owner->opened[p] = this;
                    owner->openOrder.push_back(p);
                    return true;
                }
                ~Probe() override {
                    for (auto it = owner->opened.begin(); it != owner->opened.end(); ++it)
                        if (it->second == this) { owner->opened.erase(it); break; }
                }
            };
            auto b = std::make_unique<Probe>();
            b->owner = this;
            return b;
        };
    }
};

static int programIdRequests(FakeBackend *b)
{
    int n = 0;
    for (auto &s : b->sent) if (s.find('I') != std::string::npos) ++n;
    return n;
}

static void testNoPortsReportsNone()
{
    FakeScheduler clock; Ports ports;
    UsbProbe probe(clock, ports.factory());
    std::vector<std::string> results;
    probe.start({}, [&](const std::string &p) { results.push_back(p); });
    assert(results == std::vector<std::string>{""});
    assert(!probe.active());
}

static void testIdentifiesTheRobotPort()
{
    FakeScheduler clock; Ports ports;
    UsbProbe probe(clock, ports.factory());
    std::vector<std::string> results;
    assert(probe.start({"/dev/ttyUSB0"}, [&](const std::string &p) { results.push_back(p); }));
    assert(probe.active());
    assert(!probe.start({"/dev/ttyUSB1"}, nullptr));    // one probe at a time

    FakeBackend *b = ports.opened["/dev/ttyUSB0"];
    // Nothing is asked while the firmware boots; the first request goes out at
    // 500 ms (after the 300 ms grace, on the 500 ms cadence) and then repeats
    // every 500 ms while there is no answer.
    clock.advance(400);
    assert(b->sent.empty());
    clock.advance(100);
    assert(programIdRequests(b) == 1);
    clock.advance(400);
    assert(programIdRequests(b) == 1);
    clock.advance(100);
    assert(programIdRequests(b) == 2);

    b->inject("&&I ZOWI_v2%%");
    clock.advance(UsbProbe::kTickMs);
    assert(results == std::vector<std::string>{"/dev/ttyUSB0"});
    assert(!probe.active());
    assert(ports.opened.empty());   // the probe port is closed before the callback result is used
}

static void testLegacyReplyIsAccepted()
{
    FakeScheduler clock; Ports ports;
    UsbProbe probe(clock, ports.factory());
    std::string result = "none";
    probe.start({"/dev/ttyUSB0"}, [&](const std::string &p) { result = p; });
    ports.opened["/dev/ttyUSB0"]->inject("U ZOWI_v2\n");
    clock.advance(UsbProbe::kTickMs);
    assert(result == "/dev/ttyUSB0");
}

static void testSilentPortTimesOutAndNextIsTried()
{
    FakeScheduler clock; Ports ports;
    UsbProbe probe(clock, ports.factory(), 6000);
    std::string result = "none";
    probe.start({"/dev/ttyUSB0", "/dev/ttyUSB1"}, [&](const std::string &p) { result = p; });
    assert(ports.openOrder == std::vector<std::string>{"/dev/ttyUSB0"});

    clock.advance(5900);
    assert(ports.openOrder.size() == 1);
    clock.advance(200);                      // first port timed out
    assert(ports.openOrder.size() == 2 && ports.openOrder[1] == "/dev/ttyUSB1");
    assert(ports.opened.count("/dev/ttyUSB0") == 0);   // closed

    ports.opened["/dev/ttyUSB1"]->inject("&&I App%%");
    clock.advance(UsbProbe::kTickMs);
    assert(result == "/dev/ttyUSB1");
}

static void testNobodyAnswers()
{
    FakeScheduler clock; Ports ports;
    UsbProbe probe(clock, ports.factory(), 1000);
    std::vector<std::string> results;
    probe.start({"/dev/ttyUSB0", "/dev/ttyUSB1"}, [&](const std::string &p) { results.push_back(p); });
    clock.advance(1100);
    clock.advance(1100);
    assert(results == std::vector<std::string>{""});
    assert(!probe.active());
    assert(ports.opened.empty());
    // It can be started again afterwards.
    assert(probe.start({"/dev/ttyUSB0"}, nullptr));
    probe.cancel();
}

static void testUnopenablePortsAreSkipped()
{
    FakeScheduler clock; Ports ports;
    ports.unopenable = {"/dev/ttyUSB0"};
    UsbProbe probe(clock, ports.factory());
    std::string result = "none";
    probe.start({"/dev/ttyUSB0", "/dev/ttyUSB1"}, [&](const std::string &p) { result = p; });
    assert(ports.openOrder == std::vector<std::string>{"/dev/ttyUSB1"});
    ports.opened["/dev/ttyUSB1"]->inject("&&I x%%");
    clock.advance(UsbProbe::kTickMs);
    assert(result == "/dev/ttyUSB1");

    // Every port unopenable: reports none at once.
    ports.unopenable = {"/dev/ttyUSB0", "/dev/ttyUSB1"};
    std::string result2 = "none";
    probe.start({"/dev/ttyUSB0", "/dev/ttyUSB1"}, [&](const std::string &p) { result2 = p; });
    assert(result2.empty());
}

static void testCancelIsSilent()
{
    FakeScheduler clock; Ports ports;
    UsbProbe probe(clock, ports.factory());
    bool called = false;
    probe.start({"/dev/ttyUSB0"}, [&](const std::string &) { called = true; });
    probe.cancel();
    clock.advance(10000);
    assert(!called && !probe.active() && ports.opened.empty());
}

int main()
{
    testNoPortsReportsNone();
    testIdentifiesTheRobotPort();
    testLegacyReplyIsAccepted();
    testSilentPortTimesOutAndNextIsTried();
    testNobodyAnswers();
    testUnopenablePortsAreSkipped();
    testCancelIsSilent();
    return 0;
}
