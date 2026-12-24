#include "qt_bluetooth_backend.h"

#include <zowi/connection_rules.h>

#ifndef _WIN32

#include <iostream>
#include <QDebug>
#include <QCoreApplication>
#include <chrono>
#include <thread>
#include <QBluetoothAddress>
#include <QBluetoothUuid>
#include <QBluetoothServiceInfo>
#ifdef Q_OS_LINUX
#include <QDBusReply>
#include <QDir>
#endif

static const QBluetoothUuid SPP_UUID = QBluetoothUuid(QStringLiteral("00001101-0000-1000-8000-00805F9B34FB"));
static const QString AGENT_DBUS_PATH = QStringLiteral("/edu/um/ZowiDesktop/agent");

namespace zowi {

QtBluetoothBackend::QtBluetoothBackend(QObject *parent)
    : QObject(parent)
{
    // Deliberately empty: QBluetoothLocalDevice talks to BlueZ over D-Bus
    // synchronously when constructed, and on a machine where BlueZ is absent
    // or not running that call blocks for the D-Bus timeout (~25 s). The
    // backend is built on the GUI thread before the window exists, so the
    // local device is created lazily (see localDevice()).
}

QBluetoothLocalDevice &QtBluetoothBackend::localDevice()
{
    if (m_localDevice)
        return *m_localDevice;
    m_localDevice = std::make_unique<QBluetoothLocalDevice>();
    QObject::connect(m_localDevice.get(), &QBluetoothLocalDevice::pairingFinished,
            this, [this](const QBluetoothAddress &, QBluetoothLocalDevice::Pairing pairing) {
        if (m_unpairPending && m_onUnpairResult) {
            m_unpairPending = false;
            m_onUnpairResult(pairing == QBluetoothLocalDevice::Unpaired, {});
        }
    });
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QObject::connect(m_localDevice.get(), &QBluetoothLocalDevice::errorOccurred,
#else
    QObject::connect(m_localDevice.get(),
            QOverload<QBluetoothLocalDevice::Error>::of(&QBluetoothLocalDevice::error),
#endif
            this, [this](QBluetoothLocalDevice::Error) {
        if (m_unpairPending && m_onUnpairResult) {
            m_unpairPending = false;
            m_onUnpairResult(false, "failed to unpair device");
        }
    });
    return *m_localDevice;
}

QtBluetoothBackend::~QtBluetoothBackend()
{
    stopDiscovery();
    QtBluetoothBackend::disconnect();
}

bool QtBluetoothBackend::init()
{
    return true;
}

bool QtBluetoothBackend::hasAdapter()
{
    // An adapter counts as available only if it is present AND powered on.
    // A physically present but powered-off adapter (e.g. `hciconfig` shows
    // "DOWN") cannot scan or connect, so the app must treat it as unavailable
    // and fall back to USB / demo instead of driving the Bluetooth flow.

#ifdef Q_OS_LINUX
    // Fast path: when no Bluetooth hardware is present (or the kernel
    // Bluetooth subsystem is not loaded), the D-Bus call to BlueZ inside
    // QBluetoothLocalDevice::allDevices() can block for many seconds.
    // Checking /sys/class/bluetooth/ is nearly instant and avoids the hang.
    {
        const QDir btDir("/sys/class/bluetooth");
        if (!btDir.exists() || btDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot).isEmpty())
            return false;
    }
#endif

    const auto devices = QBluetoothLocalDevice::allDevices();
    for (const auto &info : devices) {
        QBluetoothLocalDevice dev(info.address());
        if (dev.isValid() && dev.hostMode() != QBluetoothLocalDevice::HostPoweredOff)
            return true;
    }
    return false;
}

bool QtBluetoothBackend::isAdapterAvailable() const
{
    // A valid, present local adapter address means BlueZ (or the platform
    // stack) exposes at least one usable Bluetooth adapter.
    return hasAdapter();
}

void QtBluetoothBackend::startDiscovery()
{
    // Always (re)start a fresh scan. Tear down any in-progress agent so a
    // re-entered screen always sees up-to-date results instead of being
    // ignored because the backend still thinks it is scanning.
    if (m_discoveryAgent) {
        m_discoveryAgent->stop();
        delete m_discoveryAgent;
        m_discoveryAgent = nullptr;
    }

    m_discoveryAgent = new QBluetoothDeviceDiscoveryAgent(this);
    QObject::connect(m_discoveryAgent, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered,
                     this, &QtBluetoothBackend::onDeviceDiscovered);
    QObject::connect(m_discoveryAgent, &QBluetoothDeviceDiscoveryAgent::finished,
                     this, &QtBluetoothBackend::onScanFinished);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QObject::connect(m_discoveryAgent, &QBluetoothDeviceDiscoveryAgent::errorOccurred,
                     this, &QtBluetoothBackend::onScanError);
#else
    QObject::connect(m_discoveryAgent,
        QOverload<QBluetoothDeviceDiscoveryAgent::Error>::of(&QBluetoothDeviceDiscoveryAgent::error),
        this, &QtBluetoothBackend::onScanError);
#endif

    m_discoveredDevices.clear();
    m_scanning = true;
    m_discoveryAgent->start(QBluetoothDeviceDiscoveryAgent::ClassicMethod);
}

void QtBluetoothBackend::stopDiscovery()
{
    if (m_discoveryAgent && m_scanning) {
        m_discoveryAgent->stop();
        m_scanning = false;
    }
}

// ── BlueZ agent for automatic PIN entry ────────────────────────
//
// The HC-05 modules used by Zowi robots require legacy pairing with
// a fixed PIN ("1234").  Qt's Bluetooth stack shows a GUI dialog for
// this, which is useless in a CLI context.  We register our own agent
// on D-Bus so that BlueZ calls us when it needs the PIN, and we reply
// immediately with "1234".

#ifdef Q_OS_LINUX

void QtBluetoothBackend::registerBlueZAgent()
{
    if (m_agent)
        return;

    auto bus = QDBusConnection::systemBus();
    m_agentPath = AGENT_DBUS_PATH;

    m_agent.reset(new BlueZAgent(QStringLiteral("1234"), this));
    if (!bus.registerObject(m_agentPath, m_agent.get(), QDBusConnection::ExportAllSlots)) {
        m_agent.reset();
        return;
    }

    QDBusInterface agentMgr(QStringLiteral("org.bluez"), QStringLiteral("/org/bluez"),
                            QStringLiteral("org.bluez.AgentManager1"), bus);
    QDBusReply<void> reply = agentMgr.call(QStringLiteral("RegisterAgent"),
        QVariant::fromValue(QDBusObjectPath(m_agentPath)),
        QStringLiteral("KeyboardOnly"));

    if (!reply.isValid()) {
        bus.unregisterObject(m_agentPath);
        m_agent.reset();
        return;
    }

    // Make our agent the default so BlueZ routes PIN requests to it
    // instead of showing a GUI dialog (which is useless in CLI mode).
    agentMgr.call(QStringLiteral("RequestDefaultAgent"),
                  QVariant::fromValue(QDBusObjectPath(m_agentPath)));
}

QString QtBluetoothBackend::adapterPath()
{
    auto bus = QDBusConnection::systemBus();
    QDBusInterface manager(QStringLiteral("org.bluez"), QStringLiteral("/"),
                           QStringLiteral("org.freedesktop.DBus.ObjectManager"), bus);
    QDBusReply<QMap<QDBusObjectPath, QMap<QString, QMap<QString, QVariant>>>> reply =
        manager.call(QStringLiteral("GetManagedObjects"));
    if (!reply.isValid())
        return QString();
    const auto &objects = reply.value();
    for (auto it = objects.begin(); it != objects.end(); ++it) {
        if (it.value().contains(QStringLiteral("org.bluez.Adapter1")))
            return it.key().path();
    }
    return QString();
}

// Ensure the device is paired and trusted.  An untrusted (but paired) device
// still triggers a service-authorization prompt from BlueZ on every SPP
// connect; on a desktop session that prompt is routed to the DE's default
// agent (not ours), which has no usable PIN dialog and fails with
// "Cannot connect to profile/service".  Marking the device Trusted makes
// BlueZ skip the authorization prompt entirely.
void QtBluetoothBackend::ensurePairedAndTrusted(const QString &address)
{
    auto bus = QDBusConnection::systemBus();
    QString ap = adapterPath();
    if (ap.isEmpty())
        return;

    QString devPath = ap + QStringLiteral("/dev_") + address.toUpper().replace(':', '_');
    QDBusInterface dev(QStringLiteral("org.bluez"), devPath,
                       QStringLiteral("org.bluez.Device1"), bus);
    if (!dev.isValid())
        return;

    dev.setProperty("Trusted", true);

    if (!dev.property("Paired").toBool()) {
        // Pairing uses our registered default agent for the legacy PIN.
        dev.asyncCall(QStringLiteral("Pair"));
    }
}

void QtBluetoothBackend::unregisterBlueZAgent()
{
    if (!m_agent)
        return;

    auto bus = QDBusConnection::systemBus();
    QDBusInterface agentMgr(QStringLiteral("org.bluez"), QStringLiteral("/org/bluez"),
                            QStringLiteral("org.bluez.AgentManager1"), bus);
    agentMgr.call(QStringLiteral("UnregisterAgent"),
                  QVariant::fromValue(QDBusObjectPath(m_agentPath)));
    bus.unregisterObject(m_agentPath);
    m_agent.reset();
    m_agentPath.clear();
}

#else

void QtBluetoothBackend::registerBlueZAgent() {}
QString QtBluetoothBackend::adapterPath() { return QString(); }
void QtBluetoothBackend::ensurePairedAndTrusted(const QString &) {}
void QtBluetoothBackend::unregisterBlueZAgent() {}

#endif

// ── Connection ─────────────────────────────────────────────────

bool QtBluetoothBackend::connect(const std::string &address)
{
    m_deviceAddress = QString::fromStdString(address);
    m_deviceName = m_discoveredDevices.value(m_deviceAddress);

    if (m_socket) {
        m_socket->disconnectFromService();
        m_socket->deleteLater();
        m_socket = nullptr;
    }

    registerBlueZAgent();
    ensurePairedAndTrusted(m_deviceAddress);

    m_socket = new QBluetoothSocket(QBluetoothServiceInfo::RfcommProtocol, this);
    QObject::connect(m_socket, &QBluetoothSocket::connected,
                     this, &QtBluetoothBackend::onSocketConnected);
    QObject::connect(m_socket, &QBluetoothSocket::disconnected,
                     this, &QtBluetoothBackend::onSocketDisconnected);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QObject::connect(m_socket, &QBluetoothSocket::errorOccurred,
                     this, &QtBluetoothBackend::onSocketError);
#else
    QObject::connect(m_socket,
        QOverload<QBluetoothSocket::SocketError>::of(&QBluetoothSocket::error),
        this, &QtBluetoothBackend::onSocketError);
#endif
    QObject::connect(m_socket, &QBluetoothSocket::readyRead,
                     this, &QtBluetoothBackend::onDataReady);

    m_socket->connectToService(QBluetoothAddress(m_deviceAddress), SPP_UUID, QIODevice::ReadWrite);
    return true;
}

void QtBluetoothBackend::disconnect()
{
    if (m_reconnectTimer) {
        m_reconnectTimer->stop();
    }

    m_deviceAddress.clear();
    m_deviceName.clear();

    if (m_socket) {
        m_socket->disconnectFromService();

        if (QCoreApplication::instance()) {
            auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(2000);
            while (m_socket->state() != QBluetoothSocket::SocketState::UnconnectedState &&
                   std::chrono::steady_clock::now() < deadline)
            {
                QCoreApplication::processEvents(QEventLoop::AllEvents);
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }

        m_socket->deleteLater();
        m_socket = nullptr;
    }

    unregisterBlueZAgent();

    if (m_reconnectTimer) {
        m_reconnectTimer->deleteLater();
        m_reconnectTimer = nullptr;
    }
}

bool QtBluetoothBackend::send(const std::string &data)
{
    if (!m_socket || m_socket->state() != QBluetoothSocket::SocketState::ConnectedState) {
        m_pendingWrite += data;
        return true;
    }

    QByteArray bytes = QByteArray::fromStdString(data);
    m_socket->write(bytes);
    return true;
}

bool QtBluetoothBackend::isConnected() const
{
    return m_socket && m_socket->state() == QBluetoothSocket::SocketState::ConnectedState;
}

std::string QtBluetoothBackend::lastError() const
{
    return m_lastError;
}

void QtBluetoothBackend::setAutoReconnect(bool enabled, int reconnectIntervalMs)
{
    m_autoReconnect = enabled;
    m_reconnectInterval = reconnectIntervalMs;
    m_reconnectDelay = reconnectIntervalMs;
    if (!enabled && m_reconnectTimer) {
        m_reconnectTimer->stop();
    }
}

QString QtBluetoothBackend::deviceName() const
{
    return m_deviceName;
}

QString QtBluetoothBackend::deviceAddress() const
{
    return m_deviceAddress;
}

bool QtBluetoothBackend::isScanning() const
{
    return m_scanning;
}

void QtBluetoothBackend::onDeviceDiscovered(const QBluetoothDeviceInfo &device)
{
    if (device.coreConfigurations() & QBluetoothDeviceInfo::LowEnergyCoreConfiguration)
        return;

    QString name = device.name().trimmed();
    if (name.isEmpty())
        name = "(unknown)";

    QString addr = device.address().toString();
    m_discoveredDevices.insert(addr, name);

    DeviceInfo info;
    info.name = name.toStdString();
    info.address = addr.toStdString();

    if (m_onDevice) m_onDevice(info);
}

void QtBluetoothBackend::onScanFinished()
{
    m_scanning = false;
    if (m_onScanFinished) m_onScanFinished();
}

void QtBluetoothBackend::onScanError(QBluetoothDeviceDiscoveryAgent::Error error)
{
    Q_UNUSED(error)
    m_scanning = false;
    QString msg = m_discoveryAgent ? m_discoveryAgent->errorString() : QStringLiteral("Scan error");
    m_lastError = msg.toStdString();
    if (m_onError) m_onError(m_lastError);
    if (m_onScanFinished) m_onScanFinished();
}

void QtBluetoothBackend::onSocketConnected()
{
    if (m_deviceName.isEmpty())
        m_deviceName = m_discoveredDevices.value(m_deviceAddress, m_deviceAddress);

    if (m_reconnectTimer) {
        m_reconnectTimer->stop();
    }
    m_reconnectDelay = m_reconnectInterval;   // the next drop retries quickly again

    if (!m_pendingWrite.empty()) {
        QByteArray bytes = QByteArray::fromStdString(m_pendingWrite);
        m_socket->write(bytes);
        m_pendingWrite.clear();
    }

    if (m_onConnect) m_onConnect(true);
}

void QtBluetoothBackend::onSocketDisconnected()
{
    if (m_onConnect) m_onConnect(false);
    if (m_autoReconnect) startReconnectTimer();
}

void QtBluetoothBackend::onSocketError(QBluetoothSocket::SocketError error)
{
    Q_UNUSED(error)
    QString msg = m_socket ? m_socket->errorString() : QStringLiteral("Connection error");
    m_lastError = msg.toStdString();
    if (m_onError) m_onError(m_lastError);
}

void QtBluetoothBackend::onDataReady()
{
    if (!m_socket)
        return;

    QByteArray data = m_socket->readAll();
    if (m_onData) m_onData(QString::fromUtf8(data).toStdString());
}

void QtBluetoothBackend::startReconnectTimer()
{
    if (!m_deviceAddress.isEmpty()) {
        if (!m_reconnectTimer) {
            m_reconnectTimer = new QTimer(this);
            QObject::connect(m_reconnectTimer, &QTimer::timeout,
                             this, &QtBluetoothBackend::reconnectTimerTick);
        }
        // reconnectTimerTick() lengthens the wait while the robot stays away
        // (zowi::nextReconnectDelayMs) and onSocketConnected() resets it. A
        // failed attempt may report a disconnect too: leave a running loop
        // alone, or it would start again from the base step every time.
        if (!m_reconnectTimer->isActive())
            m_reconnectTimer->start(m_reconnectDelay);
    }
}

void QtBluetoothBackend::reconnectTimerTick()
{
    if (m_deviceAddress.isEmpty())
        return;
    if (m_socket && m_socket->state() == QBluetoothSocket::SocketState::ConnectedState)
        return;

    if (m_socket) {
        m_socket->disconnectFromService();
        m_socket->deleteLater();
        m_socket = nullptr;
    }

    registerBlueZAgent();
    ensurePairedAndTrusted(m_deviceAddress);

    // Wait a bit longer before the next try; onSocketConnected() stops the
    // timer and resets the wait if this one works.
    m_reconnectDelay = zowi::nextReconnectDelayMs(m_reconnectInterval, m_reconnectDelay);
    if (m_reconnectTimer)
        m_reconnectTimer->setInterval(m_reconnectDelay);

    m_socket = new QBluetoothSocket(QBluetoothServiceInfo::RfcommProtocol, this);
    QObject::connect(m_socket, &QBluetoothSocket::connected,
                     this, &QtBluetoothBackend::onSocketConnected);
    QObject::connect(m_socket, &QBluetoothSocket::disconnected,
                     this, &QtBluetoothBackend::onSocketDisconnected);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QObject::connect(m_socket, &QBluetoothSocket::errorOccurred,
                     this, &QtBluetoothBackend::onSocketError);
#else
    QObject::connect(m_socket,
        QOverload<QBluetoothSocket::SocketError>::of(&QBluetoothSocket::error),
        this, &QtBluetoothBackend::onSocketError);
#endif
    QObject::connect(m_socket, &QBluetoothSocket::readyRead,
                     this, &QtBluetoothBackend::onDataReady);

    m_socket->connectToService(QBluetoothAddress(m_deviceAddress), SPP_UUID, QIODevice::ReadWrite);
}

void QtBluetoothBackend::unpair(const std::string &address)
{
    QBluetoothAddress addr(QString::fromStdString(address));
    m_unpairPending = true;
    // If the device is already unpaired at the system level, requestPairing
    // may emit nothing, so report success immediately.
    if (localDevice().pairingStatus(addr) == QBluetoothLocalDevice::Unpaired) {
        m_unpairPending = false;
        if (m_onUnpairResult)
            m_onUnpairResult(true, {});
        return;
    }
    localDevice().requestPairing(addr, QBluetoothLocalDevice::Unpaired);
}

} // namespace zowi

#endif // _WIN32
