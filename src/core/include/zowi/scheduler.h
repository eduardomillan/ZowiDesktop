#pragma once

// Injected clock + one-shot timers for the Qt-free connection logic. The GUI
// implements it with QTimer; tests use a virtual clock that they advance by
// hand. See .local/ROBOT_CONTROLLER_REFACTOR.md.

#include <cstdint>
#include <functional>

namespace zowi {

class Scheduler {
public:
    using Callback = std::function<void()>;
    using TimerId = int;
    static constexpr TimerId kNoTimer = 0;

    virtual ~Scheduler() = default;

    // Monotonic milliseconds.
    virtual std::int64_t nowMs() const = 0;
    // Runs `cb` once after `delayMs`. Returns an id for cancel().
    virtual TimerId schedule(int delayMs, Callback cb) = 0;
    // No-op for unknown, fired or already cancelled ids.
    virtual void cancel(TimerId id) = 0;
};

} // namespace zowi
