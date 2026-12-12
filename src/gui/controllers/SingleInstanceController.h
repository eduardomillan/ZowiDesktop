#pragma once

#include <QLocalServer>
#include <QObject>
#include <QString>

// Keeps one ZowiDesktop window open (`single_instance`). The first copy listens on
// a local socket; a second copy finds it, which is the signal that the app is
// already running, so the second copy closes at once. The open copy then emits
// `otherInstanceStarted()` and shows its notice (see main.qml).
class SingleInstanceController : public QObject
{
    Q_OBJECT

public:
    explicit SingleInstanceController(QObject *parent = nullptr);

    // Socket name for this user. It is built from the home folder, so two users
    // on the same computer do not see each other's copy.
    static QString defaultName();

    // True when another copy of the app is listening on `name`. Called early at
    // start-up, before the "started" line, so a second copy only logs its warning.
    static bool anotherInstanceRunning(const QString &name);

    // Starts listening as the first copy. Returns false when the socket cannot be
    // opened; the app then runs without the check.
    bool listen(const QString &name);

signals:
    void otherInstanceStarted();

private:
    QLocalServer m_server;
};
