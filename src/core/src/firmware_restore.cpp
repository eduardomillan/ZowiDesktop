#include "zowi/firmware_restore.h"

namespace zowi {

FirmwareRestore::FirmwareRestore(Scheduler &scheduler, Env env)
    : m_scheduler(scheduler), m_env(std::move(env))
{
}

FirmwareRestore::~FirmwareRestore()
{
    cancel();
}

void FirmwareRestore::later(int delayMs, std::function<void()> fn)
{
    m_timer = m_scheduler.schedule(delayMs, [this, fn = std::move(fn)]() {
        m_timer = Scheduler::kNoTimer;
        if (m_active) fn();
    });
}

void FirmwareRestore::cancel()
{
    if (m_timer != Scheduler::kNoTimer) {
        m_scheduler.cancel(m_timer);
        m_timer = Scheduler::kNoTimer;
    }
    m_active = false;
    m_awaiting = false;
    m_cb = Callbacks{};
}

bool FirmwareRestore::start(const std::string &target, bool isUsb, Callbacks callbacks,
                            bool batteryAcknowledged)
{
    if (m_active) return false;
    m_active = true;
    m_awaiting = false;
    m_target = target;
    m_isUsb = isUsb;
    m_cb = std::move(callbacks);
    m_waitStartMs = m_scheduler.nowMs();
    if (batteryAcknowledged) enterBootloader();
    else pollBattery();
    return true;
}

// Step 1: the running firmware reports its level via &&B. Wait briefly for it,
// then, when it is below the threshold, ask the user before touching the robot.
void FirmwareRestore::pollBattery()
{
    const float level = m_env.batteryLevel ? m_env.batteryLevel() : -1.0f;
    if (level >= 0.0f || m_scheduler.nowMs() - m_waitStartMs >= kBatteryWaitMs) {
        decideBattery(level);
        return;
    }
    later(kBatteryPollMs, [this]() { pollBattery(); });
}

void FirmwareRestore::decideBattery(float level)
{
    const bool simulated = m_env.simulateLowBattery && m_env.simulateLowBattery();
    const bool low = simulated || (m_env.isLowBattery && m_env.isLowBattery(level));
    if (low) {
        m_awaiting = true;
        if (m_cb.batteryLow) m_cb.batteryLow(simulated ? kSimulatedLevel : level);
        return;   // confirmBattery() continues
    }
    enterBootloader();
}

void FirmwareRestore::confirmBattery(bool proceed)
{
    if (!m_active || !m_awaiting) return;
    m_awaiting = false;
    if (proceed) enterBootloader();
    else finish(false);
}

// Step 2.
void FirmwareRestore::enterBootloader()
{
    // Arm upload routing BEFORE any reconnect/reset work so no control polling
    // frames (&&N/&&A/&&B) reach the bootloader window, and early bootloader
    // bytes are captured.
    if (m_env.armInstaller) m_env.armInstaller();

    if (m_isUsb) {
        m_env.disconnect();
        m_env.setAutoReconnect(false, 0);
        // The Optiboot bootloader runs at another baud than the firmware: switch
        // before the reset so the reopened link already matches.
        if (m_env.setBootloaderLink) m_env.setBootloaderLink();
        const bool opened = m_env.connect(m_target);
        // Pulse DTR AFTER the port is open: the implicit auto-reset on (re)open
        // is not reliable, and pulsing before connect is a no-op.
        if (opened && m_env.isConnected() && m_env.pulseReset) m_env.pulseReset();
        // Let the MCU land in the bootloader before the first sync.
        later(kUsbSettleMs, [this, opened]() {
            afterBootloader(opened && m_env.isConnected());
        });
        return;
    }

    // Bluetooth: tear the SPP link down cleanly (reconnecting over a closing
    // socket makes BlueZ refuse), give it time to release the RFCOMM channel,
    // then reconnect to trigger the reset.
    m_env.setAutoReconnect(false, 0);
    m_env.disconnect();
    later(kBtDropMs, [this]() {
        m_env.setAutoReconnect(true, kBtReconnectIntervalMs);
        m_env.connect(m_target);
        m_waitStartMs = m_scheduler.nowMs();
        pollBtStable();
    });
}

// Wait for a stable connection after the reset cycle: the link may briefly drop
// while the robot reboots, the backend reconnects by itself.
void FirmwareRestore::pollBtStable()
{
    if (m_scheduler.nowMs() - m_waitStartMs >= kBtStableTimeoutMs) {
        afterBootloader(false);
        return;
    }
    if (m_env.isConnected()) {
        later(kBtSettleMs, [this]() {
            if (m_env.isConnected()) afterBootloader(true);
            else pollBtStable();
        });
        return;
    }
    later(kBatteryPollMs, [this]() { pollBtStable(); });
}

// Step 3.
void FirmwareRestore::afterBootloader(bool stable)
{
    if (!stable) {
        // Could not reach the bootloader.
        if (m_env.releaseInstaller) m_env.releaseInstaller();
        if (m_cb.interrupted) m_cb.interrupted();
        finish(false);
        return;
    }
    // Blocking on purpose: the backend's socket is bound to this thread, so the
    // upload must run here (the host pumps its event loop between pages).
    const bool ok = m_env.upload
        ? m_env.upload([this](int percent, std::size_t written, std::size_t total) {
              if (m_cb.progress) m_cb.progress(percent, written, total);
          })
        : false;
    afterUpload(ok);
}

// Step 4.
void FirmwareRestore::afterUpload(bool ok)
{
    m_env.setAutoReconnect(false, 0);
    // USB was reopened at the bootloader baud: go back to the operating baud and
    // reconnect to the running firmware so the app regains a usable session.
    if (m_isUsb) {
        m_env.disconnect();
        if (m_env.setRunningBaud) m_env.setRunningBaud();
        if (m_env.reconnectRunning) m_env.reconnectRunning(m_target);
    }
    if (!ok && m_cb.interrupted) m_cb.interrupted();
    finish(ok);
}

void FirmwareRestore::finish(bool success)
{
    auto done = std::move(m_cb.finished);
    cancel();
    if (done) done(success);
}

} // namespace zowi
