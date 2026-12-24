#include "RobotController.h"
#include "SessionController.h"
#include "QtScheduler.h"

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include <QClipboard>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QTemporaryFile>

#ifndef _WIN32
#include "qt_bluetooth_backend.h"
#endif
#ifdef ZOWI_HAVE_SERIAL
#ifdef _WIN32
#include "win_serial_backend.h"
#else
#include "serial_bluetooth_backend.h"
#endif
#endif
#ifdef ZOWI_HAVE_NATIVE_BT
#include "native_bluetooth_backend.h"
#endif
#include <zowi/config_store.h>
#include <zowi/session_store.h>

#ifdef ZOWI_HAVE_SERIAL
#ifdef _WIN32
using SerialBackend = zowi::WinSerialBackend;
#else
using SerialBackend = zowi::SerialBluetoothBackend;
#endif
#endif

namespace {
// Max time (ms) to wait at startup for the first Bluetooth-adapter probe (runs before
// the window is shown; the cap covers hung platform queries).
constexpr int kBtProbeWaitMs = 1000;

// Result carrier for the background Bluetooth-adapter probe. Shared with the worker
// thread so a probe still running when the platform is destroyed can finish safely.
struct BtCheckState {
    std::atomic<bool> result{false};
    std::atomic<bool> done{false};
};
} // namespace

// --- Platform services for the core (Qt / OS) --------------------------------------

class DesktopConnectionPlatform : public zowi::ConnectionPlatform {
public:
    explicit DesktopConnectionPlatform(QObject *context) : m_context(context) {}

    // Backend callbacks may come from other threads (WinRT): deliver them on the GUI
    // thread, queued like every callback was before (even from the GUI thread).
    void post(std::function<void()> task) override
    {
        QMetaObject::invokeMethod(m_context, [task = std::move(task)]() { task(); },
                                  Qt::QueuedConnection);
    }

    std::unique_ptr<zowi::BluetoothApi> createBluetoothBackend() override
    {
#ifdef ZOWI_HAVE_NATIVE_BT
        return std::make_unique<zowi::NativeBluetoothBackend>();
#else
        return std::make_unique<zowi::QtBluetoothBackend>();
#endif
    }

    std::unique_ptr<zowi::BluetoothApi> createSerialBackend(int baud, int bootDelayMs) override
    {
#ifdef ZOWI_HAVE_SERIAL
        auto serial = std::make_unique<SerialBackend>();
        serial->setBaudRate(baud);
        serial->setBootDelayMs(bootDelayMs);
        return serial;
#else
        Q_UNUSED(baud) Q_UNUSED(bootDelayMs)
        return nullptr;
#endif
    }

    std::unique_ptr<zowi::BluetoothApi> createProbeBackend(int baud) override
    {
#ifdef ZOWI_HAVE_SERIAL
        auto backend = std::make_unique<SerialBackend>();
        backend->setBaudRate(baud);
        // Disable DTR so opening the port does not reset the robot (on Windows the port
        // default asserts DTR, which triggers the Arduino auto-reset). The running
        // firmware answers commands right away.
#ifdef _WIN32
        backend->setDtrEnabled(false);
#endif
        backend->setBootDelayMs(0);
        return backend;
#else
        Q_UNUSED(baud)
        return nullptr;
#endif
    }

    bool hasSerial() const override
    {
#ifdef ZOWI_HAVE_SERIAL
        return true;
#else
        return false;
#endif
    }

    std::vector<std::string> listSerialPorts() override
    {
#ifdef ZOWI_HAVE_SERIAL
        return SerialBackend::listSerialPorts();
#else
        return {};
#endif
    }

    // The adapter is probed on a detached background thread: on machines with no
    // Bluetooth hardware the platform query can block for many seconds. A fresh probe
    // starts only when the previous one has finished; meanwhile the last known value
    // is kept so the UI never stalls.
    bool bluetoothAdapterAvailable() override
    {
        const bool finished = m_state && m_state->done.load();
        if (finished)
            m_last = m_state->result.load();
        if (!m_state || finished) {
            auto state = std::make_shared<BtCheckState>();
            m_state = state;
            std::thread([state]() {
#ifdef ZOWI_HAVE_NATIVE_BT
                state->result = zowi::NativeBluetoothBackend::hasAdapter();
#else
                state->result = zowi::QtBluetoothBackend::hasAdapter();
#endif
                state->done = true;
            }).detach();
        }
        return m_last;
    }

    // Start-up: gives the first probe a short bounded grace period (before the window
    // is shown) so a machine with Bluetooth starts in the right situation.
    bool waitFirstAdapterAnswer(int maxMs)
    {
        if (!m_state) return m_last;
        QElapsedTimer wait;
        wait.start();
        while (!m_state->done.load() && wait.elapsed() < maxMs) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 25);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        if (m_state->done.load())
            m_last = m_state->result.load();
        return m_last;
    }

    void setBootloaderLink(zowi::BluetoothApi &link, int bootloaderBaud) override
    {
#ifdef ZOWI_HAVE_SERIAL
        if (auto *serial = dynamic_cast<SerialBackend *>(&link)) {
            serial->setBaudRate(bootloaderBaud);
            // Flashing drives the bootloader explicitly via pulseReset(); no boot delay.
            serial->setBootDelayMs(0);
        }
#else
        Q_UNUSED(link) Q_UNUSED(bootloaderBaud)
#endif
    }

    void setRunningBaud(zowi::BluetoothApi &link, int baud) override
    {
#ifdef ZOWI_HAVE_SERIAL
        if (auto *serial = dynamic_cast<SerialBackend *>(&link))
            serial->setBaudRate(baud);
#else
        Q_UNUSED(link) Q_UNUSED(baud)
#endif
    }

    void pulseReset(zowi::BluetoothApi &link) override
    {
#ifdef ZOWI_HAVE_SERIAL
        if (auto *serial = dynamic_cast<SerialBackend *>(&link))
            serial->pulseReset();
#else
        Q_UNUSED(link)
#endif
    }

    // The STK500 upload blocks the GUI thread (the backend's socket is bound to it).
    void pumpEvents() override { QCoreApplication::processEvents(QEventLoop::AllEvents, 5); }

private:
    QObject *m_context;
    std::shared_ptr<BtCheckState> m_state;
    bool m_last = false;
};

// --- Session access for the core ---------------------------------------------------

// Reads the session file directly (as before); writes go through SessionController so
// the UI and the DEV view see the change. Until the session controller is set, saves
// are skipped (writable() is false).
class SessionRegistration : public zowi::RegistrationStore {
public:
    std::string get(const std::string &key, const std::string &fallback) const override
    {
        zowi::SessionStore session;
        return session.getString(key, fallback);
    }

    void set(const std::string &key, const std::string &value) override
    {
        if (!session) return;
        const QString v = QString::fromStdString(value);
        if (key == kAddress) session->saveActiveZowiDeviceAddress(v);
        else if (key == kTransport) session->saveActiveZowiTransport(v);
        else if (key == kAppId) session->saveActiveZowiAppId(v);
        else session->saveString(QString::fromStdString(key), v);
    }

    bool writable() const override { return session != nullptr; }

    SessionController *session = nullptr;
};

// --- RobotController --------------------------------------------------------------

RobotController::RobotController(QObject *parent)
    : QObject(parent)
{
    m_scheduler = new QtScheduler(this);

    zowi::ConfigStore cfg;
    QFile cfgFile(":/src/config.json");
    if (cfgFile.open(QIODevice::ReadOnly)) {
        cfg.loadFromString(cfgFile.readAll().toStdString());
        cfgFile.close();
    }
    cfg.applyOverrides();

    m_platform = std::make_unique<DesktopConnectionPlatform>(this);
    m_store = std::make_unique<SessionRegistration>();
    m_core = std::make_unique<zowi::ConnectionController>(
        *m_scheduler, *m_platform, *m_store, zowi::ConnectionConfig::fromConfig(cfg));
    m_core->setListener(this);

    // Bluetooth backend, periodic availability check, first snapshot; then a short
    // wait for the first Bluetooth-adapter answer so the registered transport wins
    // before the window is shown.
    m_core->start();
    m_core->finishStartup(m_platform->waitFirstAdapterAnswer(kBtProbeWaitMs));
}

RobotController::~RobotController()
{
    // The core goes first: it closes an in-flight USB probe and its backends while the
    // platform and the session access still exist.
    m_core.reset();
}

void RobotController::setSessionController(SessionController *session)
{
    m_session = session;
    m_store->session = session;
}

// --- Properties -------------------------------------------------------------------

bool RobotController::startupConnect() const { return m_core->startupConnect(); }
bool RobotController::startupConnectLocked() const { return m_core->startupConnectLocked(); }
int RobotController::situation() const { return static_cast<int>(m_core->situation()); }
bool RobotController::isBluetoothAvailable() const { return m_core->bluetoothAvailable(); }
bool RobotController::isUsbAvailable() const { return m_core->usbAvailable(); }
bool RobotController::isUsbZowiConfirmed() const { return m_core->usbZowiConfirmed(); }
bool RobotController::usbMismatch() const { return m_core->usbMismatch(); }
QString RobotController::usbMismatchName() const { return QString::fromStdString(m_core->usbMismatchName()); }
int RobotController::transport() const { return static_cast<int>(m_core->transportPreference()); }
int RobotController::activeTransport() const { return static_cast<int>(m_core->activeTransport()); }
bool RobotController::isConnected() const { return m_core->connected(); }
bool RobotController::isConnecting() const { return m_core->connecting(); }
bool RobotController::isScanning() const { return m_core->scanning(); }
QString RobotController::deviceName() const { return QString::fromStdString(m_core->deviceName()); }
QString RobotController::deviceAddress() const { return QString::fromStdString(m_core->deviceAddress()); }
QString RobotController::appId() const { return QString::fromStdString(m_core->appId()); }
int RobotController::battery() const { return m_core->battery(); }
int RobotController::lowBatteryThreshold() const { return m_core->lowBatteryThreshold(); }
bool RobotController::isBatteryLow() const { return m_core->batteryLow(); }
bool RobotController::isRestoring() const { return m_core->restoring(); }
bool RobotController::isAwaitingBatteryConfirm() const { return m_core->awaitingBatteryConfirm(); }

QStringList RobotController::listUsbPorts() const
{
    QStringList out;
    for (const auto &p : m_core->listUsbPorts())
        out << QString::fromStdString(p);
    return out;
}

// --- Actions ----------------------------------------------------------------------

void RobotController::setStartupConnect(bool on) { m_core->setStartupConnect(on); }
void RobotController::userDisconnect() { m_core->userDisconnect(); }
void RobotController::configureStartup(bool definedBySystem, bool configValue)
{
    m_core->configureStartup(definedBySystem, configValue);
}
void RobotController::clearUsbMismatch() { m_core->clearUsbMismatch(); }

void RobotController::setTransportPreference(int transport)
{
    const Transport t = static_cast<Transport>(transport);
    if (t != Auto && t != Bluetooth && t != Usb) return;
    m_core->setTransportPreference(static_cast<zowi::TransportKind>(t));
}

void RobotController::setDeviceName(const QString &name) { m_core->setDeviceName(name.toStdString()); }
void RobotController::setDataPollingEnabled(bool enabled) { m_core->setDataPollingEnabled(enabled); }
void RobotController::refreshTransports() { m_core->refreshTransports(); }
void RobotController::connectUsb(const QString &port) { m_core->connectUsb(port.toStdString()); }
void RobotController::startScan() { m_core->startScan(); }
void RobotController::stopScan() { m_core->stopScan(); }
void RobotController::connectToDevice(const QString &address) { m_core->connectToDevice(address.toStdString()); }
void RobotController::disconnectFromDevice() { m_core->disconnectFromDevice(); }
void RobotController::unpairDevice(const QString &address) { m_core->unpairDevice(address.toStdString()); }
void RobotController::sendData(const QString &data) { m_core->sendData(data.toStdString()); }

bool RobotController::shouldRenameOnForget(const QString &registeredAddress) const
{
    zowi::ForgetRenameInputs in;
    in.situation = m_core->situation();
    in.connected = m_core->connected();
    in.usbMismatch = m_core->usbMismatch();
    in.registeredAddress = registeredAddress.toStdString();
    in.connectedAddress = m_core->deviceAddress();
    in.robotName = m_core->deviceName();
    return zowi::shouldRenameOnForget(in);
}
void RobotController::confirmRestoreBattery(bool proceed) { m_core->confirmRestoreBattery(proceed); }

void RobotController::copyText(const QString &text)
{
    if (QGuiApplication::clipboard())
        QGuiApplication::clipboard()->setText(text);
}

void RobotController::restoreFirmware(const QString &firmwarePath, bool batteryAcknowledged)
{
    switch (m_core->checkRestore(firmwarePath.toStdString())) {
    case zowi::RestoreCheck::AlreadyRunning:
        return;
    case zowi::RestoreCheck::EmptyPath:
        m_core->failRestore(zowi::RestoreResult::EmptyPath);
        return;
    case zowi::RestoreCheck::NotConnected:
    case zowi::RestoreCheck::NoTarget:
        m_core->failRestore(zowi::RestoreResult::Failed);
        return;
    case zowi::RestoreCheck::Ok:
        break;
    }

    // The firmware library reads a file: copy a qrc resource to a temporary file.
    QString localPath = firmwarePath;
    if (firmwarePath.startsWith("qrc:/") || firmwarePath.startsWith(":/")) {
        // QFile understands ":/..." but not the "qrc:/..." URL syntax used by QML.
        QString resourcePath = firmwarePath;
        if (resourcePath.startsWith("qrc:/"))
            resourcePath.remove(0, 3); // "qrc:/foo" -> ":/foo"

        QTemporaryFile tmpFile(QDir::tempPath() + "/zowi_firmware_XXXXXX.hex");
        // Keep the file after this scope: the upload reads it later. It is removed when
        // the restore finishes.
        tmpFile.setAutoRemove(false);
        if (!tmpFile.open()) {
            m_core->failRestore(zowi::RestoreResult::TempFileFailed);
            return;
        }
        QFile resFile(resourcePath);
        if (!resFile.open(QIODevice::ReadOnly)) {
            m_core->failRestore(zowi::RestoreResult::ResourceOpenFailed, resourcePath.toStdString());
            return;
        }
        tmpFile.write(resFile.readAll());
        tmpFile.close();
        resFile.close();
        localPath = tmpFile.fileName();
    }

    m_restoreLocalPath = localPath;
    m_restoreOriginalPath = firmwarePath;
    m_core->startRestore(localPath.toStdString(), batteryAcknowledged);
}

// --- Core events -> Qt signals ----------------------------------------------------

void RobotController::onConnectedChanged(bool) { emit connectionChanged(); }
void RobotController::onConnectingChanged() { emit connectingChanged(); }
void RobotController::onScanningChanged() { emit scanningChanged(); }
void RobotController::onScanFinished() { emit scanFinished(); }
void RobotController::onDeviceDiscovered(const std::string &name, const std::string &address)
{
    emit deviceDiscovered(QString::fromStdString(name), QString::fromStdString(address));
}
void RobotController::onDeviceChanged() { emit deviceChanged(); }
void RobotController::onAppIdChanged() { emit appIdChanged(); }
void RobotController::onBatteryChanged() { emit batteryChanged(); }
void RobotController::onLowBattery(int level) { emit lowBatteryDetected(level); }
void RobotController::onDataReceived(const std::string &data) { emit dataReceived(QString::fromStdString(data)); }
void RobotController::onSoftwareAck() { emit softwareAckReceived(); }
void RobotController::onFinalAck() { emit finalAckReceived(); }

void RobotController::onError(zowi::ConnectionError code, const std::string &detail)
{
    switch (code) {
    case zowi::ConnectionError::NoUsbRobot:
        emit errorOccurred(tr("No USB robot detected"));
        break;
    case zowi::ConnectionError::UsbOpenFailed:
        emit errorOccurred(tr("Could not open the USB connection"));
        break;
    case zowi::ConnectionError::Backend:
        emit errorOccurred(QString::fromStdString(detail));
        break;
    }
}

void RobotController::onUsbIdentityMismatch() { emit usbIdentityMismatch(); }
void RobotController::onUsbMismatchChanged() { emit usbMismatchChanged(); }
void RobotController::onUnpairFinished(bool success, const std::string &message)
{
    emit unpairFinished(success, QString::fromStdString(message));
}
void RobotController::onTransportPreferenceChanged() { emit transportChanged(); }
void RobotController::onActiveTransportChanged() { emit activeTransportChanged(); }
void RobotController::onTransportsChanged() { emit transportsChanged(); }
void RobotController::onBothTransportsAvailable() { emit bothTransportsAvailable(); }
void RobotController::onSituationChanged() { emit situationChanged(); }
void RobotController::onStartupConnectChanged() { emit startupConnectChanged(); }
void RobotController::onRestoringChanged() { emit restoringChanged(); }
void RobotController::onAwaitingBatteryConfirmChanged() { emit awaitingBatteryConfirmChanged(); }
void RobotController::onRestoreStarted() { emit firmwareRestoreStarted(); }
void RobotController::onRestoreProgress(int percent, int written, int total)
{
    emit firmwareRestoreProgress(percent, written, total);
}
void RobotController::onRestoreBatteryLow(float level) { emit firmwareRestoreBatteryLow(level); }
void RobotController::onRestoreInterrupted() { emit firmwareRestoreInterrupted(); }

void RobotController::onRestoreFinished(bool success, zowi::RestoreResult result, const std::string &detail)
{
    // Clean up the temporary copy of a bundled firmware.
    if (!m_restoreLocalPath.isEmpty() && m_restoreLocalPath != m_restoreOriginalPath)
        QFile::remove(m_restoreLocalPath);
    m_restoreLocalPath.clear();
    m_restoreOriginalPath.clear();

    QString message;
    switch (result) {
    case zowi::RestoreResult::Success:
        message = tr("Firmware restored successfully");
        break;
    case zowi::RestoreResult::Failed:
        message = tr("Firmware restore failed");
        break;
    case zowi::RestoreResult::EmptyPath:
        message = tr("Firmware path is empty");
        break;
    case zowi::RestoreResult::TempFileFailed:
        message = tr("Failed to create temporary firmware file");
        break;
    case zowi::RestoreResult::ResourceOpenFailed:
        message = tr("Failed to open firmware resource: %1").arg(QString::fromStdString(detail));
        break;
    }
    emit firmwareRestoreFinished(success, message);
}

void RobotController::onLog(zowi::LogLevel level, const std::string &text)
{
    const QString line = QString::fromStdString(text);
    switch (level) {
    case zowi::LogLevel::Debug: qDebug().noquote() << line; break;
    case zowi::LogLevel::Info: qInfo().noquote() << line; break;
    case zowi::LogLevel::Warning: qWarning().noquote() << line; break;
    }
}
