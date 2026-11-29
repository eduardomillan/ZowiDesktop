#include "zowi/transport_manager.h"

#include <algorithm>

namespace zowi {

bool TransportManager::setPreference(TransportKind t)
{
    if (m_preference == t) return false;
    m_preference = t;
    return true;
}

bool TransportManager::isKnownUsbPort(const std::string &port) const
{
    return std::find(m_ports.begin(), m_ports.end(), port) != m_ports.end();
}

bool TransportManager::updatePorts(const std::vector<std::string> &ports)
{
    const bool changed = (ports != m_ports);
    m_ports = ports;
    return changed;
}

bool TransportManager::commitAvailability(bool usbChanged, bool bluetoothAvailable)
{
    const bool usb = !m_ports.empty();
    const bool changed = usbChanged || usb != m_usbAvailable
                         || bluetoothAvailable != m_bluetoothAvailable;
    m_usbAvailable = usb;
    m_bluetoothAvailable = bluetoothAvailable;
    return changed;
}

bool TransportManager::usbZowiConfirmed(const Registration &reg) const
{
    if (!reg.registered()) return false;
    if (reg.transport != TransportKind::Usb) return false;
    return isKnownUsbPort(reg.address);
}

TransportSelection TransportManager::select(const Registration &reg, const LinkFlags &link) const
{
    TransportSelection out;
    if (m_preference == TransportKind::Auto && !link.connected && !link.connecting) {
        if (reg.registered()) {
            if (reg.transport == TransportKind::Usb && m_usbAvailable) {
                if (isKnownUsbPort(reg.address)) out.usbPort = reg.address;
                out.useBackend = TransportKind::Usb;
                return out;
            }
            if (reg.transport == TransportKind::Bluetooth && m_bluetoothAvailable) {
                out.useBackend = TransportKind::Bluetooth;
                return out;
            }
        }
        // No registered Zowi (or its transport unavailable): Auto logic.
        if (m_bluetoothAvailable) {
            out.useBackend = TransportKind::Bluetooth;
            return out;
        }
        if (m_usbAvailable) {
            // Remember a previously registered USB port so the connect can use
            // it directly. Never open a port here: on Windows opening asserts
            // DTR and resets the robot.
            if (reg.registered() && isKnownUsbPort(reg.address)) out.usbPort = reg.address;
            out.useBackend = TransportKind::Usb;
            return out;
        }
    } else if (m_preference == TransportKind::Usb && m_usbAvailable && !link.connected) {
        out.useBackend = TransportKind::Usb;
    } else if (m_preference == TransportKind::Bluetooth && !link.connected) {
        out.useBackend = TransportKind::Bluetooth;
    }

    // Both present: the UI may advise unplugging the USB cable.
    out.bothAvailable = m_bluetoothAvailable && m_usbAvailable;
    return out;
}

bool TransportManager::shouldForceUsbDisconnect(const LinkFlags &link) const
{
    return link.backendIsUsb && link.connected && !m_usbPort.empty() && !isKnownUsbPort(m_usbPort);
}

bool TransportManager::shouldAutoReconnectUsb(bool usbChanged, const LinkFlags &link) const
{
    return usbChanged && link.backendIsUsb && !link.connected && !link.connecting
           && !link.timedOut && !m_usbPort.empty() && isKnownUsbPort(m_usbPort);
}

bool TransportManager::shouldReapplySelection(const LinkFlags &link)
{
    return !link.connecting && !link.connected && !link.verifyPending && !link.timedOut;
}

RecoveryAction TransportManager::postTimeoutRecovery(bool usbChanged, bool deviceAddressEmpty,
                                                     bool silentRetryPending, const LinkFlags &link) const
{
    if (!link.timedOut || link.connected || link.connecting) return RecoveryAction::None;
    // Bluetooth: probe the saved address silently (without flipping the UI back
    // to Connecting). USB cannot reconnect on its own, so a newly seen port
    // triggers a fresh, visible attempt.
    if (link.backendIsBluetooth && m_bluetoothAvailable && !deviceAddressEmpty && !silentRetryPending)
        return RecoveryAction::SilentBluetoothRetry;
    if (link.backendIsUsb && usbChanged && m_usbAvailable)
        return RecoveryAction::ReconnectUsb;
    return RecoveryAction::None;
}

bool shouldPersistRegistrationTransport(TransportKind stored, TransportKind connectedOver)
{
    if (connectedOver != TransportKind::Bluetooth && connectedOver != TransportKind::Usb) return false;
    return stored == TransportKind::Auto || stored == connectedOver;
}

} // namespace zowi
