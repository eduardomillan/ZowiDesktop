#pragma once

// Non-blocking USB identification probe, Qt-free. When no USB port is known,
// the candidate ports are tried one by one: open the port, ask the program id
// (&&I) every 500 ms and wait for the reply, up to a per-port deadline. The
// first port that answers like a Zowi wins. Driven by the injected Scheduler
// (a 100 ms tick), so the host's UI thread never blocks. The backend is built
// by the host (baud rate, DTR off, no boot delay), see the factory.
// See .local/ROBOT_CONTROLLER_REFACTOR.md, step 3.

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <zowi/bluetooth_api.h>
#include <zowi/scheduler.h>

namespace zowi {

class UsbProbe {
public:
    // Builds a serial backend configured for probing (not yet connected).
    using BackendFactory = std::function<std::unique_ptr<BluetoothApi>()>;
    // Called once with the identified port, or "" when none answered.
    using Done = std::function<void(const std::string &port)>;

    static constexpr int kTickMs = 100;
    static constexpr int kDefaultPortTimeoutMs = 6000;
    static constexpr int kFirstRequestAfterMs = 300;   // let the firmware finish booting
    static constexpr int kRequestEveryMs = 500;

    UsbProbe(Scheduler &scheduler, BackendFactory factory,
             int portTimeoutMs = kDefaultPortTimeoutMs);
    ~UsbProbe();

    bool active() const { return m_active; }
    // Starts probing `ports`. No-op returning false when a probe is already
    // running. With no ports, `done("")` is called right away.
    bool start(std::vector<std::string> ports, Done done);
    // Aborts quietly (closes the port, no callback).
    void cancel();

private:
    void nextPort();
    void tick();
    void scheduleTick();
    void finish(const std::string &port);

    Scheduler &m_scheduler;
    BackendFactory m_factory;
    int m_portTimeoutMs;

    bool m_active = false;
    Done m_done;
    std::vector<std::string> m_pending;
    std::string m_current;
    std::unique_ptr<BluetoothApi> m_backend;
    std::string m_rx;
    bool m_identified = false;
    std::int64_t m_portStartMs = 0;
    int m_lastSendMs = 0;
    Scheduler::TimerId m_tickTimer = Scheduler::kNoTimer;
};

} // namespace zowi
