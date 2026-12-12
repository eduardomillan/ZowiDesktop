#pragma once

// Firmware restore / install sequence, Qt-free and event-driven. It owns the
// ORDER and the TIMINGS of the procedure; the host provides the actions through
// `Env` (talk to the link, route data to the installer, run the blocking upload).
// All waits go through the injected Scheduler, so tests drive it with a virtual
// clock and the GUI never blocks on a wait.
//
//   1. wait (up to 2 s) for the battery level, ask for confirmation when it is low
//   2. enter the bootloader: USB = reopen at the bootloader baud + pulse reset
//      + 300 ms; Bluetooth = drop the link, 800 ms, reconnect, wait up to 10 s
//      for a stable link (+ 300 ms settle)
//   3. upload (blocking, supplied by the host)
//   4. back to the running firmware (USB: running baud + reconnect), report
//
// See .local/ROBOT_CONTROLLER_REFACTOR.md, step 4.

#include <cstddef>
#include <functional>
#include <string>

#include <zowi/scheduler.h>

namespace zowi {

class FirmwareRestore {
public:
    static constexpr int kBatteryWaitMs = 2000;
    static constexpr int kBatteryPollMs = 50;
    static constexpr int kUsbSettleMs = 300;
    static constexpr int kBtDropMs = 800;
    static constexpr int kBtStableTimeoutMs = 10000;
    static constexpr int kBtSettleMs = 300;
    static constexpr int kBtReconnectIntervalMs = 100;
    // Level reported for the simulated low battery (restore_simulate_low_battery).
    static constexpr float kSimulatedLevel = 20.0f;

    // Actions the host performs. All are called on the scheduler's thread.
    struct Env {
        std::function<float()> batteryLevel;            // -1 = not reported yet
        std::function<bool(float)> isLowBattery;
        std::function<bool()> simulateLowBattery;
        // Route incoming bytes to the installer and stop identity polling.
        std::function<void()> armInstaller;
        std::function<void()> releaseInstaller;
        // Link actions (the link is the registered Zowi's).
        std::function<void()> disconnect;
        std::function<void(bool enabled, int intervalMs)> setAutoReconnect;
        std::function<bool(const std::string &target)> connect;   // false = could not open
        std::function<bool()> isConnected;
        // USB only.
        std::function<void()> setBootloaderLink;   // bootloader baud, no boot delay
        std::function<void()> setRunningBaud;      // back to the operating baud
        std::function<void()> pulseReset;
        // Blocking STK500 upload; returns true when it succeeded.
        std::function<bool(const std::function<void(int percent, std::size_t written, std::size_t total)> &progress)> upload;
        // USB: reconnect to the running firmware after the upload.
        std::function<void(const std::string &target)> reconnectRunning;
    };

    struct Callbacks {
        std::function<void(float level)> batteryLow;   // waiting for confirmBattery()
        std::function<void(int percent, std::size_t written, std::size_t total)> progress;
        std::function<void(bool success)> finished;
        // The robot was already touched (bootloader entered or upload started) and the
        // sequence failed: it may be left without its program. Called before
        // `finished(false)`. Not called for a declined battery warning.
        std::function<void()> interrupted;
    };

    FirmwareRestore(Scheduler &scheduler, Env env);
    ~FirmwareRestore();

    bool active() const { return m_active; }
    bool awaitingConfirm() const { return m_awaiting; }

    // Starts the sequence for `target` (BT address or USB port). False (and
    // nothing happens) when one is already running. With `batteryAcknowledged`
    // the user has already been warned about a low battery and confirmed (the
    // Settings confirmation does it in one dialog), so the battery wait and
    // the second confirmation are skipped.
    bool start(const std::string &target, bool isUsb, Callbacks callbacks,
               bool batteryAcknowledged = false);
    // The user's answer to batteryLow(). Ignored when nothing is pending.
    void confirmBattery(bool proceed);
    // Drops everything quietly (no callbacks).
    void cancel();

private:
    void pollBattery();
    void decideBattery(float level);
    void enterBootloader();
    void pollBtStable();
    void afterBootloader(bool stable);
    void afterUpload(bool ok);
    void finish(bool success);
    void later(int delayMs, std::function<void()> fn);

    Scheduler &m_scheduler;
    Env m_env;
    Callbacks m_cb;
    std::string m_target;
    bool m_isUsb = false;
    bool m_active = false;
    bool m_awaiting = false;
    std::int64_t m_waitStartMs = 0;
    Scheduler::TimerId m_timer = Scheduler::kNoTimer;
};

} // namespace zowi
