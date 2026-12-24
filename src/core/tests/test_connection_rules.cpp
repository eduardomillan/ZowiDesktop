#include <cassert>
#include <zowi/connection_rules.h>

using namespace zowi;

static SituationInputs base()
{
    SituationInputs in;
    return in;
}

static void testTransportFromString()
{
    assert(transportFromString("usb") == TransportKind::Usb);
    assert(transportFromString("  USB ") == TransportKind::Usb);
    assert(transportFromString("bt") == TransportKind::Bluetooth);
    assert(transportFromString("Bluetooth") == TransportKind::Bluetooth);
    assert(transportFromString("") == TransportKind::Auto);
    assert(transportFromString("wifi") == TransportKind::Auto);
}

static void testUnregistered()
{
    auto in = base();
    assert(computeSituation(in) == Situation::Demo);
    in.bluetoothAvailable = true;
    assert(computeSituation(in) == Situation::Unregistered);
    in.bluetoothAvailable = false;
    in.usbAvailable = true;
    assert(computeSituation(in) == Situation::Unregistered);
}

static void testRegistered()
{
    auto in = base();
    in.registered = true;
    in.registeredTransport = TransportKind::Bluetooth;
    in.bluetoothAvailable = true;
    assert(computeSituation(in) == Situation::Disconnected);

    in.connecting = true;
    assert(computeSituation(in) == Situation::Connecting);
    in.connected = true;
    assert(computeSituation(in) == Situation::Connected);   // wins over connecting

    // Registered to BT, only USB present: the transport is lost.
    in = base();
    in.registered = true;
    in.registeredTransport = TransportKind::Bluetooth;
    in.usbAvailable = true;
    assert(computeSituation(in) == Situation::TransportLost);

    // Registered to USB, BT present only.
    in.registeredTransport = TransportKind::Usb;
    in.usbAvailable = false;
    in.bluetoothAvailable = true;
    assert(computeSituation(in) == Situation::TransportLost);

    // Legacy registration (unknown transport): any transport will do.
    in.registeredTransport = TransportKind::Auto;
    assert(computeSituation(in) == Situation::Disconnected);
    in.bluetoothAvailable = false;
    assert(computeSituation(in) == Situation::TransportLost);
}

static void testTimedOutPinsDemo()
{
    auto in = base();
    in.registered = true;
    in.registeredTransport = TransportKind::Usb;
    in.usbAvailable = true;
    in.timedOut = true;
    assert(computeSituation(in) == Situation::Demo);
    // A new attempt or a connection overrides the pin.
    in.connecting = true;
    assert(computeSituation(in) == Situation::Connecting);
    in.connecting = false;
    in.connected = true;
    assert(computeSituation(in) == Situation::Connected);
    // Transport lost still shows as lost, not Demo.
    in = base();
    in.registered = true;
    in.registeredTransport = TransportKind::Usb;
    in.timedOut = true;
    assert(computeSituation(in) == Situation::TransportLost);
}

static void testLowBatteryWarnsOncePerDrop()
{
    LowBatteryRule r(50.0f);
    assert(!r.isLow(-1.0f));
    assert(!r.isLow(50.0f));
    assert(r.isLow(49.0f));

    assert(!r.update(80.0f));
    assert(r.update(40.0f));    // drop: warn
    assert(!r.update(35.0f));   // still low: silent
    assert(!r.update(45.0f));
    assert(!r.update(60.0f));   // recovered: re-armed
    assert(r.update(30.0f));    // new drop: warn again

    // Unknown level re-arms too (e.g. after a disconnect).
    assert(!r.update(-1.0f));
    assert(r.update(30.0f));

    r.rearm();
    assert(r.update(30.0f));

    r.setThreshold(20.0f);
    r.rearm();
    assert(!r.update(30.0f));
    assert(r.update(10.0f));
}

static void testConnectTimeoutWithVirtualClock()
{
    ConnectTimeout t(10000);
    assert(!t.pending());
    assert(!t.poll(100000));      // nothing pending

    t.begin(1000);
    assert(t.pending());
    assert(!t.poll(10999));       // 1 ms early
    assert(!t.timedOut());
    assert(t.poll(11000));        // fires exactly once
    assert(t.timedOut());
    assert(!t.pending());
    assert(!t.poll(20000));

    t.clearTimedOut();
    assert(!t.timedOut());

    // Landing before the deadline cancels it.
    t.begin(0);
    t.cancel();
    assert(!t.poll(50000));
    assert(!t.timedOut());

    // The host's own timer can force the expiry.
    t.begin(0);
    assert(t.expire());
    assert(t.timedOut());
    assert(!t.expire());
}

static void testStandbyAndStartupConnect()
{
    auto in = base();
    in.registered = true;
    in.registeredTransport = TransportKind::Bluetooth;
    in.bluetoothAvailable = true;
    in.awaitingConnect = true;
    assert(computeSituation(in) == Situation::Standby);
    // Standby only while idle: every other fact wins over it.
    in.connecting = true;
    assert(computeSituation(in) == Situation::Connecting);
    in.connecting = false;
    in.connected = true;
    assert(computeSituation(in) == Situation::Connected);
    in.connected = false;
    in.bluetoothAvailable = false;
    assert(computeSituation(in) == Situation::TransportLost);
    in.bluetoothAvailable = true;
    in.timedOut = true;
    assert(computeSituation(in) == Situation::Demo);
    // Not registered: the flag changes nothing.
    auto un = base();
    un.usbAvailable = true;
    un.awaitingConnect = true;
    assert(computeSituation(un) == Situation::Unregistered);

    // resolveAdminSwitch: a config override layer > session choice > compiled default.
    assert(resolveAdminSwitch(true, true, true, false) == true);    // override wins over the session
    assert(resolveAdminSwitch(true, false, true, true) == false);
    assert(resolveAdminSwitch(false, true, true, false) == false);  // no override: the session choice
    assert(resolveAdminSwitch(false, false, true, true) == true);
    assert(resolveAdminSwitch(false, true, false, false) == true);  // no choice: the config value
    assert(resolveAdminSwitch(false, false, false, true) == false);

    // resolveStartupConnect: system > session choice > config layers.
    assert(resolveStartupConnect(false, false, false, false) == false);
    assert(resolveStartupConnect(false, true, false, false) == true);
    assert(resolveStartupConnect(false, false, true, true) == true);
    assert(resolveStartupConnect(false, true, true, false) == false);
    assert(resolveStartupConnect(true, false, true, true) == false);
    assert(resolveStartupConnect(true, true, true, false) == true);
}

static void testSituationTexts()
{
    const Situation all[] = {Situation::Demo, Situation::Unregistered, Situation::Connecting,
                             Situation::Connected, Situation::Disconnected,
                             Situation::TransportLost, Situation::Standby};
    const char *names[] = {"Demo", "Unregistered", "Connecting", "Connected",
                           "Disconnected", "TransportLost", "Standby"};
    for (int i = 0; i < 7; ++i) {
        assert(situationName(all[i]) == names[i]);
        assert(!situationDescription(all[i]).empty());
    }
    // The texts are distinct, so `status` never shows two situations alike.
    for (int i = 0; i < 7; ++i)
        for (int j = i + 1; j < 7; ++j)
            assert(situationDescription(all[i]) != situationDescription(all[j]));

    // The situation `status` reports, for the facts it can observe.
    SituationInputs in = base();
    in.registered = true;
    in.registeredTransport = TransportKind::Usb;
    in.usbAvailable = false;                 // the port is not there
    assert(computeSituation(in) == Situation::TransportLost);
    in.usbAvailable = true;                  // port there, robot silent
    assert(computeSituation(in) == Situation::Disconnected);
    in.connected = true;                     // robot answered
    assert(computeSituation(in) == Situation::Connected);
}

static void testShouldRenameOnForget()
{
    ForgetRenameInputs in;
    in.situation = Situation::Connected;
    in.connected = true;
    in.registeredAddress = "AA:BB:CC:DD:EE:FF";
    in.connectedAddress = "aa:bb:cc:dd:ee:ff";   // case does not matter
    in.robotName = "Pepe";
    assert(shouldRenameOnForget(in));

    // USB: the address is the port.
    ForgetRenameInputs usb = in;
    usb.registeredAddress = usb.connectedAddress = "/dev/ttyUSB0";
    assert(shouldRenameOnForget(usb));

    // Not connected right now: never open a link only to rename.
    for (Situation s : {Situation::Demo, Situation::Standby, Situation::Disconnected,
                        Situation::TransportLost, Situation::Connecting, Situation::Unregistered}) {
        ForgetRenameInputs x = in;
        x.situation = s;
        x.connected = false;
        assert(!shouldRenameOnForget(x));
    }
    ForgetRenameInputs linkDown = in;
    linkDown.connected = false;
    assert(!shouldRenameOnForget(linkDown));

    // Another robot: different address, or the one plugged in by USB.
    ForgetRenameInputs other = in;
    other.connectedAddress = "11:22:33:44:55:66";
    assert(!shouldRenameOnForget(other));
    ForgetRenameInputs mismatch = usb;
    mismatch.usbMismatch = true;
    assert(!shouldRenameOnForget(mismatch));

    // Not identified yet, already without a name, or nothing registered.
    ForgetRenameInputs noName = in;
    noName.robotName.clear();
    assert(!shouldRenameOnForget(noName));
    ForgetRenameInputs unnamed = in;
    unnamed.robotName = kUnnamedRobotName;
    assert(!shouldRenameOnForget(unnamed));
    ForgetRenameInputs unregistered = in;
    unregistered.registeredAddress.clear();
    assert(!shouldRenameOnForget(unregistered));
}

static void testReconnectBackoff()
{
    // Usual 3 s base: 3, 6, 9 s, then it stays at 9 s.
    int d = 3000;
    const int expected[] = {6000, 9000, 9000, 9000};
    for (int e : expected) {
        d = nextReconnectDelayMs(3000, d);
        assert(d == e);
    }
    // A value below the base starts from the base.
    assert(nextReconnectDelayMs(3000, 0) == 6000);
    // Never past the cap, whatever the base.
    assert(nextReconnectDelayMs(4000, 8000) == kReconnectMaxDelayMs);
    // Fast loops (firmware restore, 100 ms) and bases at or over the cap keep their pace.
    assert(nextReconnectDelayMs(100, 100) == 100);
    assert(nextReconnectDelayMs(100, 5000) == 100);
    assert(nextReconnectDelayMs(20000, 20000) == 20000);
}

int main()
{
    testReconnectBackoff();
    testShouldRenameOnForget();
    testSituationTexts();
    testStandbyAndStartupConnect();
    testTransportFromString();
    testUnregistered();
    testRegistered();
    testTimedOutPinsDemo();
    testLowBatteryWarnsOncePerDrop();
    testConnectTimeoutWithVirtualClock();
    return 0;
}
