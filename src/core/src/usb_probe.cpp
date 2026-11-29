#include "zowi/usb_probe.h"

#include <zowi/protocol.h>

namespace zowi {

UsbProbe::UsbProbe(Scheduler &scheduler, BackendFactory factory, int portTimeoutMs)
    : m_scheduler(scheduler), m_factory(std::move(factory)), m_portTimeoutMs(portTimeoutMs)
{
}

UsbProbe::~UsbProbe()
{
    cancel();
}

bool UsbProbe::start(std::vector<std::string> ports, Done done)
{
    if (m_active) return false;
    if (ports.empty()) {
        if (done) done(std::string());
        return true;
    }
    m_active = true;
    m_done = std::move(done);
    m_pending.assign(ports.begin(), ports.end());
    scheduleTick();
    nextPort();
    return true;
}

void UsbProbe::cancel()
{
    if (m_tickTimer != Scheduler::kNoTimer) {
        m_scheduler.cancel(m_tickTimer);
        m_tickTimer = Scheduler::kNoTimer;
    }
    m_backend.reset();
    m_pending.clear();
    m_done = nullptr;
    m_active = false;
}

void UsbProbe::scheduleTick()
{
    if (m_tickTimer != Scheduler::kNoTimer) m_scheduler.cancel(m_tickTimer);
    m_tickTimer = m_scheduler.schedule(kTickMs, [this]() {
        m_tickTimer = Scheduler::kNoTimer;
        tick();
    });
}

void UsbProbe::nextPort()
{
    for (;;) {
        // Close the previous port (if any) and reset the receive state.
        m_backend.reset();
        m_rx.clear();
        m_identified = false;
        m_lastSendMs = 0;

        if (m_pending.empty()) {
            finish(std::string());
            return;
        }
        m_current = m_pending.front();
        m_pending.erase(m_pending.begin());

        auto backend = m_factory();
        backend->onDataReceived([this](const std::string &data) {
            if (!m_active) return;
            m_rx += data;
            // Accept the &&I <appId>%% framed reply or the legacy "U " line form.
            if (m_rx.find("&&I ") != std::string::npos ||
                m_rx.find("\nU ") != std::string::npos ||
                m_rx.rfind("U ", 0) == 0) {
                m_identified = true;
            }
        });
        // Port could not be opened: move straight to the next candidate.
        if (!backend->connect(m_current)) continue;
        m_backend = std::move(backend);
        m_portStartMs = m_scheduler.nowMs();
        return;
    }
}

void UsbProbe::tick()
{
    if (!m_active) return;
    if (!m_backend) return;   // finished or between ports
    // Request the program id. DTR is off so the robot keeps running, but retry
    // periodically in case the firmware had not finished starting.
    const int elapsed = static_cast<int>(m_scheduler.nowMs() - m_portStartMs);
    if (!m_identified && elapsed > kFirstRequestAfterMs && elapsed - m_lastSendMs >= kRequestEveryMs) {
        m_backend->send(makeCommand(Command::GetProgramId));
        m_lastSendMs = elapsed;
    }

    if (m_identified) {
        finish(m_current);
        return;
    }
    if (elapsed >= m_portTimeoutMs) {
        nextPort();
        if (m_active) scheduleTick();
        return;
    }
    scheduleTick();
}

void UsbProbe::finish(const std::string &port)
{
    // Close the probe port before reporting, so a late callback can never see
    // state that is being torn down. `port` is a copy: m_current may alias it.
    const std::string result = port;
    auto done = std::move(m_done);
    cancel();
    if (done) done(result);
}

} // namespace zowi
