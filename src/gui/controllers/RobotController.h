#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <memory>
#include <zowi/connection_controller.h>

class SessionController;
class QtScheduler;
class DesktopConnectionPlatform;
class SessionRegistration;

// Robot connection controller: the Qt facade that QML sees as `Robot`. Despite its
// historical name it is transport agnostic (Bluetooth SPP or a USB/serial TTY).
//
// The connection itself is Qt-free and lives in src/core as zowi::ConnectionController
// (connection_controller.h), which orchestrates RobotLink, TransportManager, UsbProbe,
// FirmwareRestore and the connection rules; it is shared with the Android app and
// unit-tested with fakes and a virtual clock. This class only keeps what needs Qt or
// the OS: the properties and signals QML binds to, the QTimer-backed Scheduler, the
// platform services (concrete Bluetooth / serial backends, the Bluetooth-adapter probe
// thread, queued delivery of backend callbacks to the GUI thread), the qrc -> temp-file
// copy of the firmware and the translated texts. See docs/project/CONNECTION_CONTROLLER.md
// and docs/project/TRANSPORT_HOWTO.md.

class RobotController : public QObject, private zowi::ConnectionListener
{
    Q_OBJECT
public:
    // Keep the values stable: they are persisted to config/session.
    enum Transport { Auto = 0, Bluetooth = 1, Usb = 2 };
    Q_ENUM(Transport)

    // High-level connection situation derived from the transport state machine
    // (see docs/project/TRANSPORT_HOWTO.md). The UI reacts to this instead of
    // letting the user pick a transport manually.
    enum Situation {
        Demo = 0,          // no transport available: demo mode
        Unregistered = 1,  // transport(s) available, no Zowi registered yet
        Connecting = 2,    // attempting to (re)connect to the registered Zowi
        Connected = 3,     // registered Zowi connected
        Disconnected = 4,  // registered, transport available, not connected
        TransportLost = 5, // registered but its transport is unavailable now
        Standby = 6        // registered, manual start-up: waiting for the user to connect
    };
    Q_ENUM(Situation)

private:
    // Enum values exposed to QML (context-property objects can't reference
    // Q_ENUM members directly, so surface them as constants).
    Q_PROPERTY(int TransportAuto READ transportAuto CONSTANT)
    Q_PROPERTY(int TransportBluetooth READ transportBluetooth CONSTANT)
    Q_PROPERTY(int TransportUsb READ transportUsb CONSTANT)
    Q_PROPERTY(bool bluetoothAvailable READ isBluetoothAvailable NOTIFY transportsChanged)
    Q_PROPERTY(bool usbAvailable READ isUsbAvailable NOTIFY transportsChanged)
    // True when a Zowi is registered to USB and its registered port is present
    // right now (as opposed to usbAvailable, which is true for any serial port
    // even before it is confirmed to be a Zowi).
    Q_PROPERTY(bool usbZowiConfirmed READ isUsbZowiConfirmed NOTIFY transportsChanged)
    // A different Zowi than the registered one answered on the USB cable (the name
    // does not match). The link was dropped; this stays true, with the name that
    // answered, until the cable is unplugged, the registered Zowi answers or
    // clearUsbMismatch() is called (TB13).
    Q_PROPERTY(bool usbMismatch READ usbMismatch NOTIFY usbMismatchChanged)
    Q_PROPERTY(QString usbMismatchName READ usbMismatchName NOTIFY usbMismatchChanged)
    Q_PROPERTY(int transport READ transport NOTIFY transportChanged)
    Q_PROPERTY(int activeTransport READ activeTransport NOTIFY activeTransportChanged)
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(bool connecting READ isConnecting NOTIFY connectingChanged)
    Q_PROPERTY(bool scanning READ isScanning NOTIFY scanningChanged)
    Q_PROPERTY(QString deviceName READ deviceName NOTIFY deviceChanged)
    Q_PROPERTY(QString deviceAddress READ deviceAddress NOTIFY deviceChanged)
    // Firmware / program id reported by the robot (e.g. "&&I <appId>%%"). Empty
    // until received. Persisted to session as activeZowiAppId so the app knows
    // which firmware the connected Zowi is running.
    Q_PROPERTY(QString appId READ appId NOTIFY appIdChanged)
    Q_PROPERTY(int battery READ battery NOTIFY batteryChanged)
    // Low-battery management: one configurable threshold (`low_battery_threshold`,
    // default 50 %) shared by the status bar, the one-off warning and the
    // firmware-install confirmation.
    Q_PROPERTY(int lowBatteryThreshold READ lowBatteryThreshold CONSTANT)
    Q_PROPERTY(bool batteryLow READ isBatteryLow NOTIFY batteryChanged)
    Q_PROPERTY(bool restoring READ isRestoring NOTIFY restoringChanged)
    // True while a firmware restore waits for the user to confirm a low battery.
    // The app is not busy then (the confirmation dialog must be clickable).
    Q_PROPERTY(bool awaitingBatteryConfirm READ isAwaitingBatteryConfirm NOTIFY awaitingBatteryConfirmChanged)
    // Situation enum values surfaced to QML (context-property objects can't
    // reference Q_ENUM members directly).
    Q_PROPERTY(int SituationDemo READ situationDemo CONSTANT)
    Q_PROPERTY(int SituationUnregistered READ situationUnregistered CONSTANT)
    Q_PROPERTY(int SituationConnecting READ situationConnecting CONSTANT)
    Q_PROPERTY(int SituationConnected READ situationConnected CONSTANT)
    Q_PROPERTY(int SituationDisconnected READ situationDisconnected CONSTANT)
    Q_PROPERTY(int SituationTransportLost READ situationTransportLost CONSTANT)
    Q_PROPERTY(int SituationStandby READ situationStandby CONSTANT)
    // startup_connect (config.json + the user's choice in Settings): connect to the
    // registered Zowi at start-up. The system config file can lock it.
    Q_PROPERTY(bool startupConnect READ startupConnect WRITE setStartupConnect NOTIFY startupConnectChanged)
    Q_PROPERTY(bool startupConnectLocked READ startupConnectLocked CONSTANT)
    Q_PROPERTY(int situation READ situation NOTIFY situationChanged)

public:
    explicit RobotController(QObject *parent = nullptr);
    ~RobotController();

    int transportAuto() const { return Auto; }
    int transportBluetooth() const { return Bluetooth; }
    int transportUsb() const { return Usb; }

    int situationDemo() const { return Demo; }
    int situationUnregistered() const { return Unregistered; }
    int situationConnecting() const { return Connecting; }
    int situationConnected() const { return Connected; }
    int situationDisconnected() const { return Disconnected; }
    int situationTransportLost() const { return TransportLost; }
    int situationStandby() const { return Standby; }

    bool startupConnect() const;
    void setStartupConnect(bool on);
    // The user pressed Disconnect: drops the link and waits in Standby until Connect.
    Q_INVOKABLE void userDisconnect();
    bool startupConnectLocked() const;
    // Called once from main.cpp: resolves startup_connect (system file > saved
    // choice > config) and, when it is off, leaves the app in Standby.
    void configureStartup(bool definedBySystem, bool configValue);
    int situation() const;

    bool isBluetoothAvailable() const;
    bool isUsbAvailable() const;
    bool isUsbZowiConfirmed() const;
    bool usbMismatch() const;
    QString usbMismatchName() const;
    Q_INVOKABLE void clearUsbMismatch();
    int transport() const;
    int activeTransport() const;
    bool isConnected() const;
    bool isConnecting() const;
    bool isScanning() const;
    QString deviceName() const;
    QString deviceAddress() const;
    QString appId() const;
    int battery() const;
    int lowBatteryThreshold() const;
    // True when the robot reported a level and it is below the threshold.
    bool isBatteryLow() const;
    bool isRestoring() const;
    bool isAwaitingBatteryConfirm() const;

    Q_INVOKABLE void setTransportPreference(int transport);

    Q_INVOKABLE void setDeviceName(const QString &name);

    // Pause/resume the periodic data poll (name/appId/battery). Used while the
    // calibration screen is open so the BLE link carries only live G commands.
    Q_INVOKABLE void setDataPollingEnabled(bool enabled);

    // Transport / USB helpers.
    Q_INVOKABLE QStringList listUsbPorts() const;
    Q_INVOKABLE void refreshTransports();
    Q_INVOKABLE void connectUsb(const QString &port = QString());
    // `batteryAcknowledged`: the user was already warned about a low battery and
    // confirmed (so the restore does not ask a second time).
    Q_INVOKABLE void restoreFirmware(const QString &firmwarePath, bool batteryAcknowledged = false);

    // Share the session controller so transport persistence goes through the
    // same store the UI reads (and that emits sessionChanged for the DEV view).
    void setSessionController(SessionController *session);

    Q_INVOKABLE void startScan();
    Q_INVOKABLE void stopScan();
    Q_INVOKABLE void connectToDevice(const QString &address);
    Q_INVOKABLE void disconnectFromDevice();
    Q_INVOKABLE void copyText(const QString &text);
    Q_INVOKABLE void unpairDevice(const QString &address);
    // Forgetting: true only when the registered Zowi (registeredAddress) is the
    // robot connected and identified right now (zowi::shouldRenameOnForget).
    Q_INVOKABLE bool shouldRenameOnForget(const QString &registeredAddress) const;
    Q_INVOKABLE void sendData(const QString &data);
    Q_INVOKABLE void confirmRestoreBattery(bool proceed);

signals:
    void startupConnectChanged();
    void deviceDiscovered(const QString &name, const QString &address);
    void scanFinished();
    void connectionChanged();
    void connectingChanged();
    void scanningChanged();
    void deviceChanged();
    void batteryChanged();
    // Emitted once each time the reported battery drops below the threshold
    // (re-armed when it recovers or the robot disconnects). `level` is a percent.
    void lowBatteryDetected(int level);
    void appIdChanged();
    void dataReceived(const QString &data);
    // Emitted when the robot sends &&A%% (command accepted, not yet processed),
    // e.g. right after a movement command starts being handled.
    void softwareAckReceived();
    // Emitted when the robot sends &&F%% (command fully processed), e.g. after
    // a melody finishes playing.
    void finalAckReceived();
    void errorOccurred(const QString &message);
    void usbIdentityMismatch();
    void usbMismatchChanged();
    void firmwareRestoreStarted();
    void firmwareRestoreProgress(int percent, int written, int total);
    void firmwareRestoreFinished(bool success, const QString &message);
    // The install failed after the robot was touched: it may have no program left.
    // Emitted before firmwareRestoreFinished(false, ...). Shown on every screen (main.qml).
    void firmwareRestoreInterrupted();
    void firmwareRestoreBatteryLow(float level);
    void unpairFinished(bool success, const QString &message);
    void transportChanged();
    void activeTransportChanged();
    void transportsChanged();
    void bothTransportsAvailable();
    void restoringChanged();
    void awaitingBatteryConfirmChanged();
    void situationChanged();

private:
    // zowi::ConnectionListener: the core's events become the Qt signals above.
    void onConnectedChanged(bool connected) override;
    void onConnectingChanged() override;
    void onScanningChanged() override;
    void onScanFinished() override;
    void onDeviceDiscovered(const std::string &name, const std::string &address) override;
    void onDeviceChanged() override;
    void onAppIdChanged() override;
    void onBatteryChanged() override;
    void onLowBattery(int level) override;
    void onDataReceived(const std::string &data) override;
    void onSoftwareAck() override;
    void onFinalAck() override;
    void onError(zowi::ConnectionError code, const std::string &detail) override;
    void onUsbIdentityMismatch() override;
    void onUsbMismatchChanged() override;
    void onUnpairFinished(bool success, const std::string &message) override;
    void onTransportPreferenceChanged() override;
    void onActiveTransportChanged() override;
    void onTransportsChanged() override;
    void onBothTransportsAvailable() override;
    void onSituationChanged() override;
    void onStartupConnectChanged() override;
    void onRestoringChanged() override;
    void onAwaitingBatteryConfirmChanged() override;
    void onRestoreStarted() override;
    void onRestoreProgress(int percent, int written, int total) override;
    void onRestoreBatteryLow(float level) override;
    void onRestoreInterrupted() override;
    void onRestoreFinished(bool success, zowi::RestoreResult result, const std::string &detail) override;
    void onLog(zowi::LogLevel level, const std::string &text) override;

    QtScheduler *m_scheduler = nullptr;
    SessionController *m_session = nullptr;
    // Declared before the core so the core is destroyed first.
    std::unique_ptr<DesktopConnectionPlatform> m_platform;
    std::unique_ptr<SessionRegistration> m_store;
    std::unique_ptr<zowi::ConnectionController> m_core;

    // Restore: the file handed to the core (a temp copy of a qrc resource, removed at
    // the end) and the path the UI asked for.
    QString m_restoreLocalPath;
    QString m_restoreOriginalPath;
};
