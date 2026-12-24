#include "zowi/connection_rules.h"

#include <algorithm>
#include <cctype>

namespace zowi {

TransportKind transportFromString(const std::string &s)
{
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    std::string v = s.substr(b, e - b);
    std::transform(v.begin(), v.end(), v.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (v == "usb") return TransportKind::Usb;
    if (v == "bluetooth" || v == "bt") return TransportKind::Bluetooth;
    return TransportKind::Auto;
}

Situation computeSituation(const SituationInputs &in)
{
    if (!in.registered) {
        return (in.bluetoothAvailable || in.usbAvailable) ? Situation::Unregistered
                                                          : Situation::Demo;
    }
    // Registered: the transport is tied to the registration.
    const bool regTransportAvail =
        in.registeredTransport == TransportKind::Usb       ? in.usbAvailable :
        in.registeredTransport == TransportKind::Bluetooth ? in.bluetoothAvailable :
        (in.bluetoothAvailable || in.usbAvailable);   // legacy: unknown reg transport

    if (in.connected) return Situation::Connected;
    if (in.connecting) return Situation::Connecting;
    if (!regTransportAvail) return Situation::TransportLost;
    // The registered transport is there but the robot never answered within
    // connect_timeout: fall back to Demo instead of a permanent "Connecting".
    if (in.timedOut) return Situation::Demo;
    // Manual start-up: nothing was tried yet, so this is not a lost link.
    if (in.awaitingConnect) return Situation::Standby;
    return Situation::Disconnected;
}

std::string situationName(Situation situation)
{
    switch (situation) {
    case Situation::Demo: return "Demo";
    case Situation::Unregistered: return "Unregistered";
    case Situation::Connecting: return "Connecting";
    case Situation::Connected: return "Connected";
    case Situation::Disconnected: return "Disconnected";
    case Situation::TransportLost: return "TransportLost";
    case Situation::Standby: return "Standby";
    }
    return "Demo";
}

std::string situationDescription(Situation situation)
{
    switch (situation) {
    case Situation::Demo:
        return "no transport is available, or the robot did not answer in time";
    case Situation::Unregistered:
        return "a transport is available, but no Zowi is registered yet";
    case Situation::Connecting:
        return "trying to connect to the registered Zowi";
    case Situation::Connected:
        return "the registered Zowi is connected";
    case Situation::Disconnected:
        return "the registered Zowi is not connected, but its transport is available";
    case Situation::TransportLost:
        return "the transport of the registered Zowi is not available (unplugged, or Bluetooth is off)";
    case Situation::Standby:
        return "the registered Zowi waits until a connection is requested";
    }
    return "";
}

bool resolveStartupConnect(bool definedBySystem, bool configValue,
                           bool hasSessionChoice, bool sessionChoice)
{
    if (definedBySystem || !hasSessionChoice) return configValue;
    return sessionChoice;
}

bool shouldRenameOnForget(const ForgetRenameInputs &in)
{
    if (!in.connected || in.situation != Situation::Connected || in.usbMismatch)
        return false;
    if (in.registeredAddress.empty() || in.robotName.empty() || in.robotName == kUnnamedRobotName)
        return false;
    if (in.registeredAddress.size() != in.connectedAddress.size())
        return false;
    return std::equal(in.registeredAddress.begin(), in.registeredAddress.end(),
                      in.connectedAddress.begin(), [](unsigned char a, unsigned char b) {
                          return std::tolower(a) == std::tolower(b);
                      });
}

bool resolveAdminSwitch(bool definedByOverride, bool configValue,
                        bool hasSessionChoice, bool sessionChoice)
{
    if (definedByOverride || !hasSessionChoice) return configValue;
    return sessionChoice;
}

bool LowBatteryRule::update(float level)
{
    if (!isLow(level)) {
        m_warned = false;   // recovered (or unknown): arm the next warning
        return false;
    }
    if (m_warned) return false;
    m_warned = true;
    return true;
}

void ConnectTimeout::begin(std::int64_t nowMs)
{
    m_pending = true;
    m_deadline = nowMs + m_timeoutMs;
}

void ConnectTimeout::cancel()
{
    m_pending = false;
}

bool ConnectTimeout::poll(std::int64_t nowMs)
{
    if (!m_pending || nowMs < m_deadline) return false;
    return expire();
}

bool ConnectTimeout::expire()
{
    if (!m_pending) return false;
    m_pending = false;
    m_timedOut = true;
    return true;
}

} // namespace zowi
