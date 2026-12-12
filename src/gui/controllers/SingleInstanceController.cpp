#include "SingleInstanceController.h"

#include <QCryptographicHash>
#include <QDir>
#include <QLocalSocket>

SingleInstanceController::SingleInstanceController(QObject *parent)
    : QObject(parent)
{
    // Each connection is one more copy that tried to start: drop it and tell the window.
    connect(&m_server, &QLocalServer::newConnection, this, [this]() {
        while (QLocalSocket *client = m_server.nextPendingConnection()) {
            client->deleteLater();
            emit otherInstanceStarted();
        }
    });
}

QString SingleInstanceController::defaultName()
{
    const QByteArray digest = QCryptographicHash::hash(QDir::homePath().toUtf8(), QCryptographicHash::Sha256);
    return QStringLiteral("ZowiDesktop-") + QString::fromLatin1(digest.toHex().left(16));
}

bool SingleInstanceController::anotherInstanceRunning(const QString &name)
{
    QLocalSocket probe;
    probe.connectToServer(name);
    const bool running = probe.waitForConnected(300);
    probe.disconnectFromServer();
    return running;
}

bool SingleInstanceController::listen(const QString &name)
{
    // A socket file left by a copy that crashed would block listen(); no copy is
    // listening (anotherInstanceRunning() said so), so it is safe to remove it.
    QLocalServer::removeServer(name);
    return m_server.listen(name);
}
