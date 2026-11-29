#pragma once

// Link and identity side of the robot connection, Qt-free: identity polling
// cadence, parsing of what the robot sends, the name / appId / battery state,
// the low-battery warn-once rule and the USB identity check. The transport
// (BluetoothApi) and the timers (Scheduler) are injected, the host (the GUI
// RobotController facade) reacts through callbacks.
// See .local/ROBOT_CONTROLLER_REFACTOR.md, step 2.

#include <functional>
#include <optional>
#include <string>

#include <zowi/bluetooth_api.h>
#include <zowi/connection_rules.h>
#include <zowi/message_parser.h>
#include <zowi/robot_state.h>
#include <zowi/scheduler.h>

namespace zowi {

class RobotLink {
public:
    struct Callbacks {
        std::function<void()> nameChanged;                // name() changed
        std::function<void()> appIdChanged;               // appId() changed
        std::function<void()> batteryChanged;             // once per batch with a new level
        std::function<void(int level)> lowBatteryDetected;// once per drop below the threshold
        std::function<void()> softwareAck;                // &&A%%
        std::function<void()> finalAck;                   // &&F%%
        // The robot answered the name request while a USB identity check was
        // pending. `match` = it reports the expected (registered) name.
        std::function<void(bool match)> identityChecked;
    };

    RobotLink(Scheduler &scheduler, float lowBatteryThreshold = 50.0f);

    void setBackend(BluetoothApi *backend) { m_backend = backend; }
    void setCallbacks(Callbacks cb) { m_cb = std::move(cb); }
    // While it returns true nothing is sent to the robot (a firmware upload
    // owns the line).
    void setPausePredicate(std::function<bool()> paused) { m_paused = std::move(paused); }
    void setPollIntervalMs(int ms) { m_pollMs = ms; }

    // --- State ---
    const std::string &name() const { return m_name; }
    const std::string &appId() const { return m_appId; }
    float battery() const { return m_battery; }   // -1 = unknown
    bool connected() const { return m_connected; }
    bool verifyPending() const { return m_verifyPending; }
    bool isBatteryLow() const { return m_lowBattery.isLow(m_battery); }
    bool isLow(float level) const { return m_lowBattery.isLow(level); }
    float lowBatteryThreshold() const { return m_lowBattery.threshold(); }
    void setLowBatteryThreshold(float t) { m_lowBattery.setThreshold(t); }
    // Host-side rename (e.g. the local name edited before the robot echoes it).
    // True when it changed.
    bool setName(const std::string &name);

    // --- Link events (from the backend) ---
    // Drops any partial frame (a new backend / transport starts clean).
    void resetParser() { m_parser.reset(); }
    // The link came up. With `verifyName` set, the next name the robot reports
    // is checked against it (USB identity check) before anything else is
    // processed. Sends the first identity request and starts the poll.
    void onConnected(std::optional<std::string> verifyName = std::nullopt);
    // The link went down: stops the poll and clears name/battery/appId.
    void onDisconnected();
    // Raw bytes from the robot.
    void onData(const std::string &data);
    // The connect attempt failed or timed out: forget the name and battery
    // (the appId is kept, like before).
    void clearNameAndBattery();
    // Forget name and appId (explicit disconnect). Battery is left alone.
    void clearNameAndAppId();
    // Drops a pending USB identity check (identity checked elsewhere / aborted).
    void cancelVerify() { m_verifyPending = false; m_verifyName.clear(); }

    // --- Polling ---
    // Asks the robot for name, program id and battery (no-op when not
    // connected or paused).
    void requestData();
    // Pause/resume the periodic poll (calibration keeps the link for live G
    // commands only).
    void setPollingEnabled(bool enabled);

private:
    void processIncoming();
    void startPolling();
    void stopPolling();
    void pollTick();

    Scheduler &m_scheduler;
    BluetoothApi *m_backend = nullptr;
    Callbacks m_cb;
    std::function<bool()> m_paused;

    MessageParser m_parser;
    RobotState m_robotState;   // value application rules (shared with the CLI)
    LowBatteryRule m_lowBattery;

    std::string m_name;
    std::string m_appId;
    float m_battery = -1.0f;
    bool m_connected = false;
    bool m_verifyPending = false;
    std::string m_verifyName;

    int m_pollMs = 1200;
    Scheduler::TimerId m_pollTimer = Scheduler::kNoTimer;
};

} // namespace zowi
