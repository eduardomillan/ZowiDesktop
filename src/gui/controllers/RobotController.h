#pragma once

#include <cmath>

#include <QElapsedTimer>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <memory>
#include <string>
#include <vector>
#include <atomic>
#include <zowi/bluetooth_api.h>
#include <zowi/connection_rules.h>
#include <zowi/firmware_restore.h>
#include <zowi/robot_link.h>
#include <zowi/transport_manager.h>
#include <zowi/usb_probe.h>
#include <zowi/firmware_installer.h>

class SessionController;
class QtScheduler;

// Robot connection controller: the Qt facade that QML sees as `Robot`. Despite its
// historical name it is transport agnostic (Bluetooth SPP or a USB/serial TTY).
//
// The connection logic itself is Qt-free and lives in src/core, unit-tested with
// fakes and a virtual clock (see docs/project/TESTING.md):
//   - zowi::RobotLink        identity polling, parsing, name/appId/battery, low battery,
//                            USB identity check
//   - zowi::TransportManager availability, selection, hotplug and recovery rules
//   - zowi::UsbProbe         non-blocking USB identification of the robot
//   - zowi::FirmwareRestore  restore / install sequence
//   - zowi::computeSituation, LowBatteryRule, ConnectTimeout (connection_rules.h)
// This class only keeps what needs Qt or the OS: the properties and signals QML
// binds to, the QTimer-backed Scheduler, the Bluetooth / serial backends, the
// Bluetooth-adapter probe thread, the qrc -> temp-file copy and the blocking
// STK500 upload call. The transport is not chosen by the user: the registered
// Zowi's transport (`activeZowiTransport`) wins and changing it requires
// forgetting the Zowi. See docs/project/TRANSPORT_HOWTO.md for the design and
// .local/ROBOT_CONTROLLER_REFACTOR.md for the refactor.

// Result carrier for the background Bluetooth-adapter probe (see
// RobotController::pollTransports). Shared with the worker thread so a probe
// that is still running when the controller is destroyed can finish safely
// without touching a destroyed instance.
struct BtCheckState {
    std::atomic<bool> result{false};
    std::atomic<bool> done{false};
};

class RobotController : public QObject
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

    bool startupConnect() const { return m_startupConnect; }
    void setStartupConnect(bool on);
    // The user pressed Disconnect: drops the link and waits in Standby until Connect.
    Q_INVOKABLE void userDisconnect();
    bool startupConnectLocked() const { return m_startupConnectLocked; }
    // Called once from main.cpp: resolves startup_connect (system file > saved
    // choice > config) and, when it is off, leaves the app in Standby.
    void configureStartup(bool definedBySystem, bool configValue);
    int situation() const;

    bool isBluetoothAvailable() const;
    bool isUsbAvailable() const;
    bool isUsbZowiConfirmed() const;
    bool usbMismatch() const { return m_usbMismatch; }
    QString usbMismatchName() const { return m_usbMismatchName; }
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
    int lowBatteryThreshold() const { return static_cast<int>(std::lround(m_link->lowBatteryThreshold())); }
    // True when the robot reported a level and it is below the threshold.
    bool isBatteryLow() const { return m_link->isBatteryLow(); }
    bool isRestoring() const { return m_restoring; }
    bool isAwaitingBatteryConfirm() const { return m_restore && m_restore->awaitingConfirm(); }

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
    void setSessionController(SessionController *session) { m_session = session; }

    Q_INVOKABLE void startScan();
    Q_INVOKABLE void stopScan();
    Q_INVOKABLE void connectToDevice(const QString &address);
    Q_INVOKABLE void disconnectFromDevice();
    Q_INVOKABLE void copyText(const QString &text);
    Q_INVOKABLE void unpairDevice(const QString &address);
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
    void wireLink();
    void setConnecting(bool value);
    // Fired when a connection attempt outlives connect_timeout (config.json):
    // cancels the attempt and drops the situation into Demo instead of hanging
    // on "Connecting..." forever.
    void onConnectTimeout();

    // Backend management.
    void useBluetoothBackend();
    void useSerialBackend();
    void wireBackend();
    void setActiveTransport(Transport t);

    // Situation state machine helpers. computeSituation() derives the current
    // Situation from availability + registration + connection; maybeEmitSituation()
    // recomputes and emits situationChanged() only when it actually changed.
    Situation computeSituation() const;
    void maybeEmitSituation();
    // Persist the transport the active Zowi was registered with (bt/usb) so the
    // transport stays tied to the registration.
    void persistRegistrationTransport(Transport t);
    Situation m_situation = Demo;
    // Manual start-up: no connection attempt has been made yet; cleared by the
    // first attempt (the user pressing Connect, or a wizard registration).
    bool m_awaitingConnect = false;
    bool m_startupConnect = false;
    bool m_startupConnectLocked = false;

    // Hotplug / detection.
    void pollTransports();
    // Picks the backend from availability + registration + (legacy) preference.
    // Called by refreshTransports() and re-run whenever availability changes
    // while idle, so the connection is never left on a non-registered
    // transport once a transport appears/disappears.
    void applyTransportSelection();
    // Non-blocking USB identification probe (see connectUsb). When no port is
    // known, the candidate ports are probed one by one on the GUI thread,
    // driven by the core UsbProbe: the serial backend's QSocketNotifier delivers
    // bytes through the event loop, so probing never blocks the GUI. It used
    // to spin synchronously for up to kProbeTimeoutMs per port, which froze
    // the splash→home transition for USB-registered devices.
    void startUsbProbe(const QStringList &ports);
    // The port is taken by value: it may alias the in-flight probe session,
    // which the implementation destroys before the port is used.
    void finishUsbProbe(QString port);

    // Firmware restore. The sequence (battery check + confirmation, bootloader
    // entry, reconnection, result) lives in core (zowi::FirmwareRestore) and is
    // driven by the scheduler; this class does the Qt/OS parts: the qrc -> temp
    // file copy, the backend actions and the blocking STK500 upload (the
    // backend's socket is bound to the GUI thread, so it cannot run elsewhere).
    void setupRestore();
    void finishRestore(bool success);
    void setRestoring(bool value);

    // Firmware upload orchestrator (shared with CLI and future hosts).
    zowi::FirmwareInstaller m_firmwareInstaller;

    // Restore context carried from restoreFirmware() (GUI thread) to the
    // post-upload continuation.
    QString m_restoreLocalPath;
    QString m_restoreOriginalPath;
    std::unique_ptr<zowi::FirmwareRestore> m_restore;

    std::unique_ptr<zowi::BluetoothApi> m_backend;
    Transport m_backendKind = Bluetooth;   // which backend is currently built
    Transport m_activeTransport = Bluetooth; // transport actually in use

    void setUsbMismatch(bool on, const QString &name = QString());
    bool m_usbMismatch = false;
    QString m_usbMismatchName;
    bool m_connected = false;
    bool m_connecting = false;
    bool m_scanning = false;
    QString m_deviceAddress;
    // Link + identity logic (name/appId/battery, poll, parsing, low battery,
    // USB identity check) lives in core; this class forwards to it.
    QtScheduler *m_scheduler = nullptr;
    std::unique_ptr<zowi::RobotLink> m_link;

    // Transport rules and availability (core). The facade owns the backends
    // and the OS queries (serial ports, the Bluetooth adapter probe).
    zowi::TransportManager m_transports;
    // Non-blocking USB identity probe (core); destroyed before the backends.
    std::unique_ptr<zowi::UsbProbe> m_usbProbe;
    QString usbPort() const { return QString::fromStdString(m_transports.usbPort()); }
    void setUsbPort(const QString &p) { m_transports.setUsbPort(p.toStdString()); }
    QStringList knownUsbPorts() const;
    zowi::LinkFlags linkFlags() const;
    zowi::Registration registration() const;
    QTimer m_pollTimer;
    int m_usbBaud = 9600;
    int m_usbBootloaderBaud = 115200;
    // Max time (ms) for any connection attempt before falling back to Demo.
    QTimer m_connectTimer;             // single-shot, armed by setConnecting(true)
    QElapsedTimer m_clock;              // monotonic ms fed to the core rules
    zowi::ConnectTimeout m_connectRule; // core bookkeeping; timedOut() pins the situation to Demo
    int m_connectTimeoutMs = 10000;
    // True while a background demo-mode retry is in flight (no UI state).
    bool m_silentRetryPending = false;
    SessionController *m_session = nullptr;
    bool m_restoring = false;
    bool m_simulateLowBattery = false; // TEMP: force low-battery dialog for testing

    // The Bluetooth adapter is probed on a detached background thread: on
    // machines with no Bluetooth hardware the platform query can block for
    // many seconds, so the GUI thread must never call it synchronously. The
    // worker owns the state (shared_ptr), so a probe still running at teardown
    // can finish without touching a destroyed controller.
    std::shared_ptr<BtCheckState> m_btCheckState;
    bool m_btAvailLast = false;   // last completed probe result
};
