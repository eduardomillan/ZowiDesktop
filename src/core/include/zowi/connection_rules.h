#pragma once

// Pure connection rules shared by every host (GUI, CLI, future web): the
// situation state machine, the low-battery warn-once rule and the connect
// timeout bookkeeping. No Qt, no I/O, no timers: callers feed in the facts
// (and, for the timeout, the current time) so the rules can be tested with a
// virtual clock. See .local/ROBOT_CONTROLLER_REFACTOR.md.

#include <cstdint>
#include <string>

namespace zowi {

// Which transport. Values are persisted/exposed to QML: keep them stable.
enum class TransportKind { Auto = 0, Bluetooth = 1, Usb = 2 };

// "usb" -> Usb, "bt"/"bluetooth" -> Bluetooth (case/space insensitive),
// anything else -> Auto.
TransportKind transportFromString(const std::string &s);

// High-level connection situation (docs/project/TRANSPORT_HOWTO.md). Values
// are exposed to QML: keep them stable.
enum class Situation {
    Demo = 0,          // no transport available (or the attempt timed out)
    Unregistered = 1,  // transport(s) available, no Zowi registered yet
    Connecting = 2,    // attempting to (re)connect to the registered Zowi
    Connected = 3,     // registered Zowi connected
    Disconnected = 4,  // registered, transport available, not connected
    TransportLost = 5, // registered but its transport is unavailable now
    Standby = 6        // registered, transport available, waiting for the user to connect
};

struct SituationInputs {
    bool registered = false;                              // a Zowi address is saved
    TransportKind registeredTransport = TransportKind::Auto; // Auto = legacy/unknown
    bool bluetoothAvailable = false;
    bool usbAvailable = false;
    bool connected = false;
    bool connecting = false;
    bool timedOut = false;   // last attempt outlived connect_timeout
    // Manual start-up (startup_connect off): no attempt has been made yet and
    // none will be until the user asks. Only matters while idle.
    bool awaitingConnect = false;
};

Situation computeSituation(const SituationInputs &in);

// Names and one-line explanations of the situations for the CLI (`status`).
// English, like the rest of the CLI output.
std::string situationName(Situation situation);
std::string situationDescription(Situation situation);

// startup_connect: whether the app connects to the registered Zowi by itself
// at start-up. Priority: the system config file (when it defines the key, the
// user cannot change it) > the user's choice saved in the session > the other
// config layers (environment, user file, compiled default).
bool resolveStartupConnect(bool definedBySystem, bool configValue,
                           bool hasSessionChoice, bool sessionChoice);

// Forgetting Zowi may leave the robot without a name ("#", the firmware's "not
// baptized" name) so the next registration asks for one. Only when the
// registered Zowi is the robot connected right now and identified: the
// situation is Connected, the link is up, there is no other robot on USB, the
// connected address (Bluetooth MAC or USB port) is the registered one (case
// insensitive) and the robot has said its name, which is not "#" already.
// Never a connection opened only to rename (TB21).
struct ForgetRenameInputs {
    Situation situation = Situation::Demo;
    bool connected = false;
    bool usbMismatch = false;
    std::string registeredAddress;
    std::string connectedAddress;
    std::string robotName;
};
inline constexpr const char *kUnnamedRobotName = "#";
bool shouldRenameOnForget(const ForgetRenameInputs &in);

// Administrator switches (achievements layer / content locking / quiz waiting time).
// Priority: system file > environment > user file (any of them defining the key wins)
// > the choice left in the session by `zowi_cli` > the compiled default.
bool resolveAdminSwitch(bool definedByOverride, bool configValue,
                        bool hasSessionChoice, bool sessionChoice);

// Low battery: one threshold, warn once per drop. update() returns true only
// the first time the level is below the threshold; it re-arms when the level
// recovers or becomes unknown (negative), or on rearm() (e.g. disconnect).
class LowBatteryRule {
public:
    explicit LowBatteryRule(float threshold = 50.0f) : m_threshold(threshold) {}
    float threshold() const { return m_threshold; }
    void setThreshold(float t) { m_threshold = t; }
    // True when the robot reported a level (>= 0) and it is below the threshold.
    bool isLow(float level) const { return level >= 0.0f && level < m_threshold; }
    bool update(float level);
    void rearm() { m_warned = false; }
private:
    float m_threshold;
    bool m_warned = false;
};

// Connect-attempt timeout. A host that owns a real timer calls expire() when
// it fires; tests (or hosts without timers) can call poll(nowMs) instead.
// timedOut() pins the situation to Demo until clearTimedOut().
class ConnectTimeout {
public:
    explicit ConnectTimeout(int timeoutMs = 10000) : m_timeoutMs(timeoutMs) {}
    int timeoutMs() const { return m_timeoutMs; }
    void setTimeoutMs(int ms) { m_timeoutMs = ms; }

    void begin(std::int64_t nowMs);   // an attempt starts
    void cancel();                    // the attempt ended (landed or failed)
    bool pending() const { return m_pending; }
    // Time check: true exactly once, when the pending attempt is overdue.
    bool poll(std::int64_t nowMs);
    // Forced expiry (the host's timer fired). True if an attempt was pending.
    bool expire();
    bool timedOut() const { return m_timedOut; }
    void clearTimedOut() { m_timedOut = false; }
private:
    int m_timeoutMs;
    bool m_pending = false;
    bool m_timedOut = false;
    std::int64_t m_deadline = 0;
};

// Bluetooth auto-reconnect pacing. While the robot is off or out of range the
// backends retry the saved address; each failed attempt waits one base step
// longer (3, 6, 9 s with the usual 3 s base), up to
// kReconnectMaxDelayMs, and a successful connect starts again from the base.
// Fast loops (base below kReconnectBackoffMinBaseMs, e.g. the 100 ms reconnect
// after a firmware restore) keep their pace.
inline constexpr int kReconnectMaxDelayMs = 9000;
inline constexpr int kReconnectBackoffMinBaseMs = 1000;

// The wait before the next attempt, after one that failed with currentMs.
inline int nextReconnectDelayMs(int baseMs, int currentMs)
{
    if (baseMs < kReconnectBackoffMinBaseMs || baseMs >= kReconnectMaxDelayMs)
        return baseMs;
    if (currentMs < baseMs)
        currentMs = baseMs;
    const int next = currentMs + baseMs;
    return next > kReconnectMaxDelayMs ? kReconnectMaxDelayMs : next;
}

} // namespace zowi
