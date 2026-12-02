#include "controllers/OnlineRankingClient.h"
#include "controllers/RankingController.h"
#include "controllers/SessionController.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QThread>

#include <functional>
#include <iostream>

class RankingServer {
public:
    RankingServer()
    {
        QObject::connect(&server, &QTcpServer::newConnection, [&]() {
            while (auto *socket = server.nextPendingConnection()) {
                QObject::connect(socket, &QTcpSocket::readyRead, [this, socket]() {
                    QByteArray data = socket->peek(socket->bytesAvailable());
                    const int end = data.indexOf("\r\n\r\n");
                    if (end < 0) return;
                    int length = 0;
                    for (const auto &line : data.left(end).split('\n')) {
                        if (line.toLower().startsWith("content-length:"))
                            length = line.mid(15).trimmed().toInt();
                    }
                    if (data.size() < end + 4 + length) return;
                    data = socket->read(end + 4 + length);
                    if (data.startsWith("GET ")) {
                        if (!registered) {
                            firstRead = socket;
                        } else {
                            reply(socket, QString("{\"generated\":\"now\",\"players\":["
                                                  "{\"number\":%1,\"total\":100}]}")
                                              .arg(number).toUtf8());
                        }
                    } else if (data.startsWith("POST /submit ")) {
                        const auto body = QJsonDocument::fromJson(data.mid(end + 4)).object();
                        number = body.value("number").toInt();
                        registered = true;
                        reply(socket, R"({"token":"test-token","total":100,"position":1})");
                    } else {
                        reply(socket, "{}");
                    }
                });
                QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            }
        });
    }

    bool listen() { return server.listen(QHostAddress::LocalHost); }
    QString url() const { return QString("http://127.0.0.1:%1").arg(server.serverPort()); }
    void finishFirstRead() { reply(firstRead, R"({"generated":"before","players":[]})"); }

    QPointer<QTcpSocket> firstRead;
    bool registered = false;
    int number = 0;

private:
    static void reply(QTcpSocket *socket, const QByteArray &body)
    {
        if (!socket) return;
        socket->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: "
                      + QByteArray::number(body.size()) + "\r\n\r\n" + body);
        socket->disconnectFromHost();
    }

    QTcpServer server;
};

static bool waitUntil(const std::function<bool()> &condition)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < 5000) {
        QCoreApplication::processEvents();
        QThread::msleep(1);
    }
    return condition();
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const QByteArray path = dir.path().toUtf8();
    qputenv("HOME", path);
    qputenv("XDG_CONFIG_HOME", path);
    qputenv("APPDATA", path);

    RankingServer server;
    if (!server.listen()) return 1;
    RankingController ranking;
    SessionController session;
    OnlineRankingClient online(&ranking, true, server.url() + "/ranking.json", server.url());
    online.setSession(&session);
    online.setSharing(true);
    if (online.shareState() != OnlineRankingClient::NotQualified) {
        std::cerr << "An empty installation must explain why there is no score to share\n";
        return 1;
    }
    if (!waitUntil([&]() { return !server.firstRead.isNull(); })) {
        std::cerr << "Initial ranking request did not reach the server\n";
        return 1;
    }

    ranking.recordScore("zowi_says", 12);
    if (!waitUntil([&]() { return online.shareState() == OnlineRankingClient::Shared; })) {
        std::cerr << "First score was not shared\n";
        return 1;
    }
    server.finishFirstRead();
    if (!waitUntil([&]() { return online.worldState() == OnlineRankingClient::Ready && !online.world().isEmpty(); })) {
        std::cerr << "The world ranking did not refresh after the first score was shared\n";
        return 1;
    }
    const auto row = online.world().first().toMap();
    if (row.value("number").toInt() != server.number || row.value("total").toInt() != 100
        || !row.value("own").toBool() || !online.registered()) {
        std::cerr << "The new player's ranking was displayed incorrectly\n";
        return 1;
    }
    std::cout << "Fresh installation sharing and ranking display OK\n";
    return 0;
}
