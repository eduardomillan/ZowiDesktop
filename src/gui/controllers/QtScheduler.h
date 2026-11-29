#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QTimer>

#include <zowi/scheduler.h>

// zowi::Scheduler on top of QTimer: the Qt implementation of the injected
// clock/timers used by the Qt-free connection logic in core.
class QtScheduler : public QObject, public zowi::Scheduler
{
public:
    explicit QtScheduler(QObject *parent = nullptr) : QObject(parent) { m_clock.start(); }

    std::int64_t nowMs() const override { return m_clock.elapsed(); }

    TimerId schedule(int delayMs, Callback cb) override
    {
        const TimerId id = ++m_next;
        auto *t = new QTimer(this);
        t->setSingleShot(true);
        t->setTimerType(Qt::PreciseTimer);
        m_timers.insert(id, t);
        QObject::connect(t, &QTimer::timeout, this, [this, id, cb = std::move(cb)]() {
            // Forget the timer first: the callback may schedule again.
            if (QTimer *self = m_timers.take(id)) self->deleteLater();
            cb();
        });
        t->start(delayMs);
        return id;
    }

    void cancel(TimerId id) override
    {
        if (QTimer *t = m_timers.take(id)) {
            t->stop();
            t->deleteLater();
        }
    }

private:
    QElapsedTimer m_clock;
    QHash<TimerId, QTimer *> m_timers;
    TimerId m_next = 0;
};
