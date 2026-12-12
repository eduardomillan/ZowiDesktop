#pragma once

// Orchestration of the robot connection, Qt-free: it ties together RobotLink (identity
// and data), TransportManager (availability, selection, hotplug, recovery), UsbProbe
// (USB identification), FirmwareRestore (restore / install), ConnectTimeout and the
// situation rules, plus the saved registration. The GUI's RobotController is a thin Qt
// facade over it; the Android app (NDK/JNI) uses it directly.
//
// Threading: no threads of its own. Every call, and every callback of the injected
// objects, runs on the thread of the injected Scheduler. Backend callbacks that come from
// other threads are handed to ConnectionPlatform::post(), which must run them later on
// that thread (the GUI uses a queued Qt call; Android a Handler).
//
// JNI-friendly boundary: abstract interfaces (no templates of our own), no exceptions
// escaping, std::string for the bytes on the wire, plain structs or JSON for state.
// See docs/project/CONNECTION_CONTROLLER.md.

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <zowi/bluetooth_api.h>
#include <zowi/connection_rules.h>
#include <zowi/firmware_installer.h>
#include <zowi/firmware_restore.h>
#include <zowi/robot_link.h>
#include <zowi/scheduler.h>
#include <zowi/transport_manager.h>
#include <zowi/usb_probe.h>

namespace zowi {

class ConfigStore;

// --- Values ------------------------------------------------------------------------

// Errors reported through ConnectionListener::onError. The host turns them into texts.
enum class ConnectionError {
    NoUsbRobot,      // no USB robot answered (or the system has no serial support)
    UsbOpenFailed,   // the USB port could not be opened
    Backend          // a message of the backend itself (in `detail`)
};

// How a firmware restore ended (ConnectionListener::onRestoreFinished).
enum class RestoreResult {
    Success,
    Failed,              // not connected, no target, or the sequence failed
    EmptyPath,           // no firmware file given
    TempFileFailed,      // host: the temporary copy could not be created
    ResourceOpenFailed   // host: the bundled firmware could not be read (`detail` = path)
};

// What checkRestore() found before a restore starts.
enum class RestoreCheck { Ok, AlreadyRunning, EmptyPath, NotConnected, NoTarget };

enum class LogLevel { Debug, Info, Warning };

// Settings of the connection (from config.json; see fromConfig()).
struct ConnectionConfig {
    int usbBaud = 9600;                 // usb_baud: running firmware
    int usbBootloaderBaud = 115200;     // usb_bootloader_baud: firmware upload
    int connectTimeoutMs = 10000;       // connect_timeout
    float lowBatteryThreshold = 50.0f;  // low_battery_threshold
    bool simulateLowBattery = false;    // restore_simulate_low_battery (testing)
    int pollIntervalMs = 2500;          // how often availability is checked
    int probeTimeoutMs = 6000;          // USB identification per port
    int serialBootDelayMs = 5000;       // the control link waits for the robot to start

    // Reads the keys above from a config store with the overrides applied. Missing or
    // invalid values keep the defaults.
    static ConnectionConfig fromConfig(const ConfigStore &config);
};

// A snapshot of everything the UI shows. stateJson() has the same fields.
struct ConnectionState {
    Situation situation = Situation::Demo;
    bool connected = false;
    bool connecting = false;
    bool scanning = false;
    std::string deviceName;
    std::string deviceAddress;
    std::string appId;
    int battery = -1;                 // percent, -1 = unknown
    bool batteryLow = false;
    int lowBatteryThreshold = 50;
    TransportKind transportPreference = TransportKind::Auto;
    TransportKind activeTransport = TransportKind::Bluetooth;
    bool bluetoothAvailable = false;
    bool usbAvailable = false;
    bool usbZowiConfirmed = false;
    bool usbMismatch = false;
    std::string usbMismatchName;
    bool restoring = false;
    bool awaitingBatteryConfirm = false;
    bool startupConnect = false;
    bool startupConnectLocked = false;
};

// --- Interfaces the host provides --------------------------------------------------

// Platform services. All methods are called on the scheduler's thread, except post(),
// which backends may call from any thread.
class ConnectionPlatform {
public:
    virtual ~ConnectionPlatform() = default;

    // Runs `task` later on the scheduler's thread, after the current call returns.
    virtual void post(std::function<void()> task) = 0;

    // Backends. createSerialBackend / createProbeBackend may return nullptr when the
    // system has no serial support (then hasSerial() is false).
    virtual std::unique_ptr<BluetoothApi> createBluetoothBackend() = 0;
    // Control link at the running baud; `bootDelayMs` lets the robot finish starting.
    virtual std::unique_ptr<BluetoothApi> createSerialBackend(int baud, int bootDelayMs) = 0;
    // USB identification: must not reset the robot (no DTR pulse, no boot delay).
    virtual std::unique_ptr<BluetoothApi> createProbeBackend(int baud) = 0;
    virtual bool hasSerial() const = 0;
    // Serial ports present now (cheap: must not open them).
    virtual std::vector<std::string> listSerialPorts() = 0;

    // Bluetooth adapter: called once per availability check. Returns the last known
    // answer and may start a new check in the background (the platform query can block
    // for seconds on machines without Bluetooth).
    virtual bool bluetoothAdapterAvailable() = 0;

    // USB firmware upload on the serial control backend.
    virtual void setBootloaderLink(BluetoothApi &serial, int bootloaderBaud) = 0;
    virtual void setRunningBaud(BluetoothApi &serial, int baud) = 0;
    virtual void pulseReset(BluetoothApi &serial) = 0;
    // Lets the host process its events during the blocking firmware upload.
    virtual void pumpEvents() = 0;
};

// The session keys of the registered Zowi. get() reads the current saved value
// (`fallback` when the key is missing); set() saves it.
class RegistrationStore {
public:
    static constexpr const char *kAddress = "activeZowiDeviceAddress";
    static constexpr const char *kName = "activeZowiName";
    static constexpr const char *kTransport = "activeZowiTransport";
    static constexpr const char *kAppId = "activeZowiAppId";
    static constexpr const char *kTransportPreference = "transport";
    static constexpr const char *kStartupConnect = "startupConnect";

    virtual ~RegistrationStore() = default;
    virtual std::string get(const std::string &key, const std::string &fallback = std::string()) const = 0;
    virtual void set(const std::string &key, const std::string &value) = 0;
    // False while the host has no writable session yet: saves are skipped then.
    virtual bool writable() const { return true; }
};

// RegistrationStore over the session file (SessionStore), for hosts that do not need
// their own: every get() reads the file again, every set() writes it.
class SessionRegistrationStore : public RegistrationStore {
public:
    // `configDir` pins the folder of the session file (empty = platform default).
    explicit SessionRegistrationStore(std::string configDir = std::string());
    std::string get(const std::string &key, const std::string &fallback = std::string()) const override;
    void set(const std::string &key, const std::string &value) override;
private:
    std::string m_configDir;
};

// Events for the host. Every method has an empty default.
class ConnectionListener {
public:
    virtual ~ConnectionListener() = default;
    virtual void onConnectedChanged(bool /*connected*/) {}
    virtual void onConnectingChanged() {}
    virtual void onScanningChanged() {}
    virtual void onScanFinished() {}
    virtual void onDeviceDiscovered(const std::string & /*name*/, const std::string & /*address*/) {}
    virtual void onDeviceChanged() {}          // name or address
    virtual void onAppIdChanged() {}
    virtual void onBatteryChanged() {}
    virtual void onLowBattery(int /*level*/) {}
    virtual void onDataReceived(const std::string & /*data*/) {}
    virtual void onSoftwareAck() {}            // &&A%%
    virtual void onFinalAck() {}               // &&F%%
    virtual void onError(ConnectionError /*code*/, const std::string & /*detail*/) {}
    virtual void onUsbIdentityMismatch() {}
    virtual void onUsbMismatchChanged() {}
    virtual void onUnpairFinished(bool /*success*/, const std::string & /*message*/) {}
    virtual void onTransportPreferenceChanged() {}
    virtual void onActiveTransportChanged() {}
    virtual void onTransportsChanged() {}
    virtual void onBothTransportsAvailable() {}
    virtual void onSituationChanged() {}
    virtual void onStartupConnectChanged() {}
    virtual void onRestoringChanged() {}
    virtual void onAwaitingBatteryConfirmChanged() {}
    virtual void onRestoreStarted() {}
    virtual void onRestoreProgress(int /*percent*/, int /*written*/, int /*total*/) {}
    virtual void onRestoreBatteryLow(float /*level*/) {}
    virtual void onRestoreFinished(bool /*success*/, RestoreResult /*result*/, const std::string & /*detail*/) {}
    // A restore failed after the robot was touched: it may have no program left.
    // Sent before onRestoreFinished(false, ...).
    virtual void onRestoreInterrupted() {}
    virtual void onLog(LogLevel /*level*/, const std::string & /*text*/) {}
};

// --- The controller ----------------------------------------------------------------

class ConnectionController {
public:
    // The references must outlive the controller.
    ConnectionController(Scheduler &scheduler, ConnectionPlatform &platform,
                         RegistrationStore &store, const ConnectionConfig &config = ConnectionConfig());
    ~ConnectionController();
    ConnectionController(const ConnectionController &) = delete;
    ConnectionController &operator=(const ConnectionController &) = delete;

    // Not owned; nullptr = no events.
    void setListener(ConnectionListener *listener) { m_listener = listener; }

    // --- Start-up -------------------------------------------------------------------
    // Builds the Bluetooth backend, starts the periodic availability check and takes
    // the first snapshot. The host may then wait a moment for its first Bluetooth
    // adapter answer and call finishStartup() with it.
    void start();
    void finishStartup(bool bluetoothAvailable);
    // startup_connect: system file > the user's saved choice > config. When it is off,
    // the controller waits in Standby until a connection is asked.
    void configureStartup(bool definedBySystem, bool configValue);

    // --- State ----------------------------------------------------------------------
    ConnectionState state() const;
    std::string stateJson() const;
    Situation situation() const { return m_situation; }
    bool connected() const;          // the backend reports a live link
    bool connecting() const { return m_connecting; }
    bool scanning() const { return m_scanning; }
    std::string deviceName() const { return m_link->name(); }
    std::string deviceAddress() const { return m_deviceAddress; }
    std::string appId() const { return m_link->appId(); }
    int battery() const;              // percent, -1 = unknown
    int lowBatteryThreshold() const;
    bool batteryLow() const { return m_link->isBatteryLow(); }
    TransportKind transportPreference() const { return m_transports.preference(); }
    TransportKind activeTransport() const { return m_activeTransport; }
    bool bluetoothAvailable() const { return m_transports.bluetoothAvailable(); }
    bool usbAvailable() const { return m_transports.usbAvailable(); }
    bool usbZowiConfirmed() const;
    bool usbMismatch() const { return m_usbMismatch; }
    std::string usbMismatchName() const { return m_usbMismatchName; }
    bool restoring() const { return m_restoring; }
    bool awaitingBatteryConfirm() const { return m_restore && m_restore->awaitingConfirm(); }
    bool startupConnect() const { return m_startupConnect; }
    bool startupConnectLocked() const { return m_startupConnectLocked; }
    std::vector<std::string> listUsbPorts() const;

    // --- Actions --------------------------------------------------------------------
    void connectToDevice(const std::string &address);        // Bluetooth
    void connectUsb(const std::string &port = std::string()); // "" = known port, or probe
    void disconnectFromDevice();
    void userDisconnect();            // disconnect and stay in Standby until asked again
    void startScan();
    void stopScan();
    void unpairDevice(const std::string &address);
    void sendData(const std::string &data);
    void setDeviceName(const std::string &name);
    void setDataPollingEnabled(bool enabled);
    void setTransportPreference(TransportKind transport);
    void setStartupConnect(bool on);
    void refreshTransports();
    void clearUsbMismatch();

    // --- Firmware restore -----------------------------------------------------------
    // 1. checkRestore(path): whether a restore can start (logs a warning when one runs).
    // 2. The host prepares a local file (e.g. copies a bundled resource); if that fails,
    //    failRestore(code, detail).
    // 3. startRestore(localPath, batteryAcknowledged): runs the sequence; the end comes
    //    through onRestoreFinished().
    RestoreCheck checkRestore(const std::string &firmwarePath) const;
    void startRestore(const std::string &localHexPath, bool batteryAcknowledged = false);
    void failRestore(RestoreResult result, const std::string &detail = std::string());
    void confirmRestoreBattery(bool proceed);

private:
    template <typename F> void notify(F &&f) const { if (m_listener) f(*m_listener); }
    void log(LogLevel level, const std::string &text) const;

    void useBluetoothBackend();
    void useSerialBackend();
    void wireBackend();
    void wireLink();
    void setupRestore();
    void setActiveTransport(TransportKind t);
    void setConnecting(bool value);
    void onConnectTimeout();
    void setUsbMismatch(bool on, const std::string &name = std::string());
    void setRestoring(bool value);
    void finishRestore(bool success);

    void handleConnectionChanged(bool connected);
    void handleData(const std::string &data);
    void handleError(const std::string &message);

    Situation computeSituation() const;
    void maybeEmitSituation();
    void persistRegistrationTransport(TransportKind t);
    Registration registration() const;
    LinkFlags linkFlags() const;
    std::string restoreTarget() const;

    void schedulePoll();
    void pollTransports();
    void applyTransportSelection();
    void startUsbProbe(const std::vector<std::string> &ports);
    void finishUsbProbe(std::string port);

    Scheduler &m_scheduler;
    ConnectionPlatform &m_platform;
    RegistrationStore &m_store;
    ConnectionConfig m_config;
    ConnectionListener *m_listener = nullptr;
    // Lets queued backend callbacks see that the controller is gone.
    std::shared_ptr<bool> m_alive = std::make_shared<bool>(true);

    FirmwareInstaller m_installer;
    std::unique_ptr<FirmwareRestore> m_restore;
    std::string m_restoreLocalPath;
    std::unique_ptr<BluetoothApi> m_backend;
    TransportKind m_backendKind = TransportKind::Bluetooth;
    TransportKind m_activeTransport = TransportKind::Bluetooth;
    std::unique_ptr<RobotLink> m_link;
    TransportManager m_transports;
    std::unique_ptr<UsbProbe> m_usbProbe;

    Situation m_situation = Situation::Demo;
    bool m_awaitingConnect = false;
    bool m_startupConnect = false;
    bool m_startupConnectLocked = false;
    bool m_connected = false;        // last connection callback
    bool m_connecting = false;
    bool m_scanning = false;
    bool m_silentRetryPending = false;
    bool m_usbMismatch = false;
    std::string m_usbMismatchName;
    bool m_restoring = false;
    std::string m_deviceAddress;

    ConnectTimeout m_connectRule;
    Scheduler::TimerId m_connectTimer = Scheduler::kNoTimer;
    Scheduler::TimerId m_pollTimer = Scheduler::kNoTimer;
};

} // namespace zowi
