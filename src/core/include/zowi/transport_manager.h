#pragma once

// Transport side of the robot connection, Qt-free: which transports are
// available (Bluetooth / USB ports), which one the registered Zowi uses, which
// backend to build, and the rules for hotplug, auto-reconnect and recovery
// after a connect timeout. It decides; the host (the GUI RobotController
// facade) owns the backends and the OS queries (serial-port enumeration, the
// Bluetooth adapter probe) and does what it is told.
// See .local/ROBOT_CONTROLLER_REFACTOR.md, step 3.

#include <optional>
#include <string>
#include <vector>

#include <zowi/connection_rules.h>

namespace zowi {

// The saved Zowi: its address (empty = none registered) and its transport.
struct Registration {
    std::string address;
    TransportKind transport = TransportKind::Auto;   // Auto = legacy / unknown
    bool registered() const { return !address.empty(); }
};

// What applyTransportSelection() decided.
struct TransportSelection {
    std::optional<TransportKind> useBackend;   // build/keep this backend (Bluetooth or Usb)
    std::optional<std::string> usbPort;        // remember this port for the next connect
    bool bothAvailable = false;                // tell the UI both transports are present
};

// What pollTransports() does after a connect timeout, while idle.
enum class RecoveryAction { None, SilentBluetoothRetry, ReconnectUsb };

// State of the connection when a rule is evaluated.
struct LinkFlags {
    bool connected = false;
    bool connecting = false;
    bool timedOut = false;         // last attempt outlived connect_timeout
    bool verifyPending = false;    // USB identity check in flight
    bool backendIsBluetooth = false;
    bool backendIsUsb = false;
};

class TransportManager {
public:
    // --- Preference (user/persisted; Auto follows the registration) ---
    TransportKind preference() const { return m_preference; }
    // True when it changed.
    bool setPreference(TransportKind t);

    // --- Availability ---
    bool bluetoothAvailable() const { return m_bluetoothAvailable; }
    bool usbAvailable() const { return m_usbAvailable; }
    const std::vector<std::string> &knownUsbPorts() const { return m_ports; }
    bool isKnownUsbPort(const std::string &port) const;
    // The USB port in use / remembered for the next connect (may be empty).
    const std::string &usbPort() const { return m_usbPort; }
    void setUsbPort(const std::string &port) { m_usbPort = port; }

    // Step 1 of a poll: record the ports now present. True when the list changed.
    bool updatePorts(const std::vector<std::string> &ports);
    // Step 2: record availability (USB = at least one port). `usbChanged` is
    // the result of updatePorts(). True when anything changed.
    bool commitAvailability(bool usbChanged, bool bluetoothAvailable);
    // Test/preview hook: force both flags without touching the ports.
    void forceAvailability(bool bluetooth, bool usb) { m_bluetoothAvailable = bluetooth; m_usbAvailable = usb; }

    // True when a Zowi is registered to USB and its port is present right now.
    bool usbZowiConfirmed(const Registration &reg) const;

    // --- Rules ---
    // Which backend to use, from preference + registration + availability.
    // Bluetooth is preferred in Auto; USB is the fallback when there is no
    // Bluetooth adapter. A registered Zowi's transport wins when it is there.
    TransportSelection select(const Registration &reg, const LinkFlags &link) const;

    // The connected USB port disappeared: drop the link.
    bool shouldForceUsbDisconnect(const LinkFlags &link) const;
    // The USB port came back while idle on the USB backend: reconnect to it.
    bool shouldAutoReconnectUsb(bool usbChanged, const LinkFlags &link) const;
    // After an availability change: re-run the selection only when idle, so a
    // live attempt is never yanked.
    static bool shouldReapplySelection(const LinkFlags &link);
    // Idle after a connect timeout (Demo): keep probing silently.
    RecoveryAction postTimeoutRecovery(bool usbChanged, bool deviceAddressEmpty,
                                       bool silentRetryPending, const LinkFlags &link) const;

private:
    TransportKind m_preference = TransportKind::Auto;
    bool m_bluetoothAvailable = false;
    bool m_usbAvailable = false;
    std::vector<std::string> m_ports;
    std::string m_usbPort;
};

// The registered transport is bound to the registration and must never be
// silently migrated by a reconnect on the other transport: it is only written
// when none is stored yet (legacy session) or the value already matches.
bool shouldPersistRegistrationTransport(TransportKind stored, TransportKind connectedOver);

} // namespace zowi
