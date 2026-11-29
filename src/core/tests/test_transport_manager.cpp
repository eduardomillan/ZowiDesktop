#include <cassert>
#include <string>
#include <vector>

#include <zowi/transport_manager.h>

using namespace zowi;

using Ports = std::vector<std::string>;

static TransportManager withAvail(bool bt, const Ports &ports)
{
    TransportManager m;
    m.updatePorts(ports);
    m.commitAvailability(true, bt);
    return m;
}

static void testAvailabilityTracking()
{
    TransportManager m;
    assert(!m.bluetoothAvailable() && !m.usbAvailable());

    bool usbChanged = m.updatePorts({"/dev/ttyUSB0"});
    assert(usbChanged);
    assert(m.commitAvailability(usbChanged, false));
    assert(m.usbAvailable() && !m.bluetoothAvailable());
    assert(m.isKnownUsbPort("/dev/ttyUSB0") && !m.isKnownUsbPort("/dev/ttyUSB1"));

    // Same ports and adapter: nothing changed.
    usbChanged = m.updatePorts({"/dev/ttyUSB0"});
    assert(!usbChanged);
    assert(!m.commitAvailability(usbChanged, false));

    // Bluetooth appears late (the background probe finished).
    assert(m.commitAvailability(false, true));
    assert(m.bluetoothAvailable());

    // Unplugged.
    usbChanged = m.updatePorts({});
    assert(usbChanged && m.commitAvailability(usbChanged, true) && !m.usbAvailable());
}

static void testPreference()
{
    TransportManager m;
    assert(m.preference() == TransportKind::Auto);
    assert(!m.setPreference(TransportKind::Auto));
    assert(m.setPreference(TransportKind::Usb) && m.preference() == TransportKind::Usb);
}

static void testAutoPrefersBluetooth()
{
    auto m = withAvail(true, {"/dev/ttyUSB0"});
    auto sel = m.select(Registration{}, LinkFlags{});
    assert(sel.useBackend == TransportKind::Bluetooth);
    assert(!sel.usbPort);

    // No adapter: USB is the fallback.
    m = withAvail(false, {"/dev/ttyUSB0"});
    sel = m.select(Registration{}, LinkFlags{});
    assert(sel.useBackend == TransportKind::Usb);

    // Nothing at all: nothing to select.
    m = withAvail(false, {});
    sel = m.select(Registration{}, LinkFlags{});
    assert(!sel.useBackend && !sel.bothAvailable);
}

static void testRegisteredTransportWins()
{
    // Registered over USB: honoured even though Bluetooth is available, and
    // the registered port is remembered when it is present.
    auto m = withAvail(true, {"/dev/ttyUSB0", "/dev/ttyUSB1"});
    Registration reg{"/dev/ttyUSB1", TransportKind::Usb};
    auto sel = m.select(reg, LinkFlags{});
    assert(sel.useBackend == TransportKind::Usb);
    assert(sel.usbPort == std::string("/dev/ttyUSB1"));

    // Registered over Bluetooth, USB present too.
    reg = Registration{"AA:BB", TransportKind::Bluetooth};
    sel = m.select(reg, LinkFlags{});
    assert(sel.useBackend == TransportKind::Bluetooth);

    // Registered over USB but its transport is gone: Auto falls back to Bluetooth.
    m = withAvail(true, {});
    reg = Registration{"/dev/ttyUSB1", TransportKind::Usb};
    sel = m.select(reg, LinkFlags{});
    assert(sel.useBackend == TransportKind::Bluetooth);

    // Registered over USB, only other USB ports: the stale port is not remembered.
    m = withAvail(false, {"/dev/ttyUSB0"});
    sel = m.select(reg, LinkFlags{});
    assert(sel.useBackend == TransportKind::Usb && !sel.usbPort);
}

static void testSelectionLeavesLiveLinkAlone()
{
    auto m = withAvail(true, {"/dev/ttyUSB0"});
    LinkFlags connected; connected.connected = true;
    auto sel = m.select(Registration{}, connected);
    assert(!sel.useBackend);
    assert(sel.bothAvailable);     // still advises about the second transport
    LinkFlags connecting; connecting.connecting = true;
    assert(!m.select(Registration{}, connecting).useBackend);
}

static void testExplicitPreference()
{
    auto m = withAvail(true, {"/dev/ttyUSB0"});
    m.setPreference(TransportKind::Usb);
    assert(m.select(Registration{}, LinkFlags{}).useBackend == TransportKind::Usb);
    m.setPreference(TransportKind::Bluetooth);
    assert(m.select(Registration{}, LinkFlags{}).useBackend == TransportKind::Bluetooth);
    LinkFlags connected; connected.connected = true;
    assert(!m.select(Registration{}, connected).useBackend);
}

static void testBothAvailableFlag()
{
    auto m = withAvail(true, {"/dev/ttyUSB0"});
    m.setPreference(TransportKind::Bluetooth);
    assert(m.select(Registration{}, LinkFlags{}).bothAvailable);
    // The Auto branches that pick a backend return before the notice, like before.
    m.setPreference(TransportKind::Auto);
    assert(!m.select(Registration{}, LinkFlags{}).bothAvailable);
}

static void testUsbZowiConfirmed()
{
    auto m = withAvail(false, {"/dev/ttyUSB0"});
    assert(m.usbZowiConfirmed(Registration{"/dev/ttyUSB0", TransportKind::Usb}));
    assert(!m.usbZowiConfirmed(Registration{"/dev/ttyUSB1", TransportKind::Usb}));
    assert(!m.usbZowiConfirmed(Registration{"/dev/ttyUSB0", TransportKind::Bluetooth}));
    assert(!m.usbZowiConfirmed(Registration{}));
}

static void testForceDisconnectWhenPortVanishes()
{
    TransportManager m;
    m.updatePorts({"/dev/ttyUSB0"});
    m.setUsbPort("/dev/ttyUSB0");
    LinkFlags f; f.backendIsUsb = true; f.connected = true;
    assert(!m.shouldForceUsbDisconnect(f));
    m.updatePorts({});
    assert(m.shouldForceUsbDisconnect(f));
    f.connected = false;
    assert(!m.shouldForceUsbDisconnect(f));
    f.connected = true; f.backendIsUsb = false;
    assert(!m.shouldForceUsbDisconnect(f));
}

static void testAutoReconnectWhenPortReturns()
{
    TransportManager m;
    m.setUsbPort("/dev/ttyUSB0");
    m.updatePorts({"/dev/ttyUSB0"});
    LinkFlags f; f.backendIsUsb = true;
    assert(m.shouldAutoReconnectUsb(true, f));
    assert(!m.shouldAutoReconnectUsb(false, f));      // the list did not change
    f.connecting = true;
    assert(!m.shouldAutoReconnectUsb(true, f));
    f.connecting = false; f.timedOut = true;
    assert(!m.shouldAutoReconnectUsb(true, f));       // Demo: recovery handles it
    f.timedOut = false; f.connected = true;
    assert(!m.shouldAutoReconnectUsb(true, f));
    m.updatePorts({"/dev/ttyUSB7"});
    f.connected = false;
    assert(!m.shouldAutoReconnectUsb(true, f));       // a different port
}

static void testReapplySelectionOnlyWhenIdle()
{
    LinkFlags f;
    assert(TransportManager::shouldReapplySelection(f));
    f.connecting = true;   assert(!TransportManager::shouldReapplySelection(f));
    f = {}; f.connected = true;     assert(!TransportManager::shouldReapplySelection(f));
    f = {}; f.verifyPending = true; assert(!TransportManager::shouldReapplySelection(f));
    f = {}; f.timedOut = true;      assert(!TransportManager::shouldReapplySelection(f));
}

static void testPostTimeoutRecovery()
{
    auto m = withAvail(true, {"/dev/ttyUSB0"});
    LinkFlags f; f.timedOut = true; f.backendIsBluetooth = true;
    assert(m.postTimeoutRecovery(false, false, false, f) == RecoveryAction::SilentBluetoothRetry);
    assert(m.postTimeoutRecovery(false, true, false, f) == RecoveryAction::None);   // no saved address
    assert(m.postTimeoutRecovery(false, false, true, f) == RecoveryAction::None);   // one retry at a time

    f = {}; f.timedOut = true; f.backendIsUsb = true;
    assert(m.postTimeoutRecovery(true, false, false, f) == RecoveryAction::ReconnectUsb);
    assert(m.postTimeoutRecovery(false, false, false, f) == RecoveryAction::None);  // nothing new plugged

    // Not in Demo, or already busy: nothing to do.
    f.timedOut = false;
    assert(m.postTimeoutRecovery(true, false, false, f) == RecoveryAction::None);
    f.timedOut = true; f.connecting = true;
    assert(m.postTimeoutRecovery(true, false, false, f) == RecoveryAction::None);

    // Bluetooth went away: no silent retry.
    auto noBt = withAvail(false, {});
    f = {}; f.timedOut = true; f.backendIsBluetooth = true;
    assert(noBt.postTimeoutRecovery(false, false, false, f) == RecoveryAction::None);
}

static void testRegistrationTransportIsNeverMigrated()
{
    using K = TransportKind;
    assert(shouldPersistRegistrationTransport(K::Auto, K::Usb));         // legacy session
    assert(shouldPersistRegistrationTransport(K::Usb, K::Usb));
    assert(shouldPersistRegistrationTransport(K::Bluetooth, K::Bluetooth));
    assert(!shouldPersistRegistrationTransport(K::Bluetooth, K::Usb));   // transient USB link
    assert(!shouldPersistRegistrationTransport(K::Usb, K::Bluetooth));
    assert(!shouldPersistRegistrationTransport(K::Usb, K::Auto));
}

int main()
{
    testAvailabilityTracking();
    testPreference();
    testAutoPrefersBluetooth();
    testRegisteredTransportWins();
    testSelectionLeavesLiveLinkAlone();
    testExplicitPreference();
    testBothAvailableFlag();
    testUsbZowiConfirmed();
    testForceDisconnectWhenPortVanishes();
    testAutoReconnectWhenPortReturns();
    testReapplySelectionOnlyWhenIdle();
    testPostTimeoutRecovery();
    testRegistrationTransportIsNeverMigrated();
    return 0;
}
