#pragma once

// Test doubles shared by the connection-logic tests: a virtual clock and a fake
// transport backend. See docs/project/TESTING.md.

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <zowi/bluetooth_api.h>
#include <zowi/scheduler.h>

namespace zowi {

// Virtual clock: timers fire only when the test advances time.
class FakeScheduler : public Scheduler {
public:
    std::int64_t nowMs() const override { return m_now; }
    TimerId schedule(int delayMs, Callback cb) override {
        const TimerId id = ++m_next;
        m_timers[id] = {m_now + delayMs, std::move(cb)};
        return id;
    }
    void cancel(TimerId id) override { m_timers.erase(id); }
    void advance(int ms) {
        const std::int64_t target = m_now + ms;
        for (;;) {
            TimerId best = 0;
            std::int64_t when = target + 1;
            for (auto &[id, t] : m_timers)
                if (t.first <= target && t.first < when) { best = id; when = t.first; }
            if (!best) break;
            auto cb = std::move(m_timers[best].second);
            m_timers.erase(best);
            m_now = when;
            cb();
        }
        m_now = target;
    }
    size_t pending() const { return m_timers.size(); }
private:
    std::int64_t m_now = 0;
    TimerId m_next = 0;
    std::map<TimerId, std::pair<std::int64_t, Callback>> m_timers;
};

// Records what is sent; the test injects data and connection changes.
class FakeBackend : public BluetoothApi {
public:
    bool init() override { return true; }
    void startDiscovery() override {}
    void stopDiscovery() override {}
    bool connect(const std::string &address) override { ++connectCalls; connectedTo = address; return openOk; }
    void disconnect() override { ++disconnectCalls; connected = false; }
    bool send(const std::string &d) override { sent.push_back(d); return true; }
    bool isConnected() const override { return connected; }
    std::string lastError() const override { return {}; }
    void setAutoReconnect(bool, int) override {}
    void unpair(const std::string &) override {}
    bool connected = false;
    bool openOk = true;            // connect() result
    std::string connectedTo;
    std::vector<std::string> sent;
    // Test hook: pretend the robot sent `data`.
    void inject(const std::string &data) { if (m_onData) m_onData(data); }
    // Test hook: the link went up or down (as a real backend reports it).
    void emitConnected(bool c) { connected = c; if (m_onConnect) m_onConnect(c); }
    void emitError(const std::string &message) { if (m_onError) m_onError(message); }
    int connectCalls = 0;
    int disconnectCalls = 0;
};


} // namespace zowi
