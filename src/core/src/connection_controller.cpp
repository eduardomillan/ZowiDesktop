#include <zowi/connection_controller.h>

#include <cmath>

#include <nlohmann/json.hpp>

#include <zowi/config_store.h>
#include <zowi/session_store.h>
#include <zowi/transport_constants.h>

// This is the orchestration that used to live in the GUI's RobotController
// (src/gui/controllers/RobotController.cpp), moved here unchanged in order and rules:
// the comments keep the reasons that were given there.

namespace zowi {

namespace {

std::string boolText(bool v) { return v ? "true" : "false"; }

std::string transportName(TransportKind t)
{
    switch (t) {
    case TransportKind::Bluetooth: return "bluetooth";
    case TransportKind::Usb: return "usb";
    case TransportKind::Auto: break;
    }
    return "auto";
}

std::string situationKey(Situation s)
{
    return situationName(s);
}

std::string joined(const std::vector<std::string> &items)
{
    std::string out;
    for (const auto &item : items) {
        if (!out.empty()) out += ",";
        out += item;
    }
    return out;
}

std::string trimmedCopy(const std::string &text)
{
    const auto b = text.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return std::string();
    const auto e = text.find_last_not_of(" \t\r\n");
    return text.substr(b, e - b + 1);
}

} // namespace

// --- ConnectionConfig -------------------------------------------------------------

ConnectionConfig ConnectionConfig::fromConfig(const ConfigStore &config)
{
    ConnectionConfig c;
    try {
        const std::string b = config.get("usb_baud");
        if (!b.empty()) c.usbBaud = std::stoi(b);
    } catch (...) {}
    try {
        const std::string b = config.get("usb_bootloader_baud");
        if (!b.empty()) c.usbBootloaderBaud = std::stoi(b);
    } catch (...) {}
    try {
        const std::string t = config.get("connect_timeout");
        if (!t.empty()) c.connectTimeoutMs = std::stoi(t);
    } catch (...) {}
    // TEMP (restore battery dialog test): force a low-battery reading so the
    // confirmation dialog appears without waiting for the real battery to drain.
    try {
        const std::string s = config.get("restore_simulate_low_battery");
        c.simulateLowBattery = (s == "true" || s == "1");
    } catch (...) {}
    try {
        const std::string t = config.get("low_battery_threshold");
        if (!t.empty()) c.lowBatteryThreshold = std::stof(t);
    } catch (...) {}
    return c;
}

// --- SessionRegistrationStore -------------------------------------------------------

SessionRegistrationStore::SessionRegistrationStore(std::string configDir)
    : m_configDir(std::move(configDir))
{
}

std::string SessionRegistrationStore::get(const std::string &key, const std::string &fallback) const
{
    SessionStore session("ZowiDesktop", "ZowiApp", m_configDir);
    return session.getString(key, fallback);
}

void SessionRegistrationStore::set(const std::string &key, const std::string &value)
{
    SessionStore session("ZowiDesktop", "ZowiApp", m_configDir);
    session.setString(key, value);
}

// --- Construction -----------------------------------------------------------------

ConnectionController::ConnectionController(Scheduler &scheduler, ConnectionPlatform &platform,
                                           RegistrationStore &store, const ConnectionConfig &config)
    : m_scheduler(scheduler), m_platform(platform), m_store(store), m_config(config)
{
    m_link = std::make_unique<RobotLink>(m_scheduler);
    m_link->setPausePredicate([this]() { return m_installer.isEnabled(); });
    m_link->setLowBatteryThreshold(m_config.lowBatteryThreshold);
    wireLink();
    setupRestore();

    // The user's transport preference is persisted in the session store.
    m_transports.setPreference(transportFromString(
        m_store.get(RegistrationStore::kTransportPreference, "auto")));

    m_connectRule.setTimeoutMs(m_config.connectTimeoutMs);

    // USB identity probe: the serial backend it opens is built by the platform
    // (baud, DTR off so the robot is not reset, no boot delay).
    const int probeBaud = m_config.usbBaud;
    m_usbProbe = std::make_unique<UsbProbe>(
        m_scheduler,
        [this, probeBaud]() -> std::unique_ptr<BluetoothApi> {
            if (!m_platform.hasSerial()) return nullptr;
            return m_platform.createProbeBackend(probeBaud);
        },
        m_config.probeTimeoutMs);
}

ConnectionController::~ConnectionController()
{
    *m_alive = false;
    if (m_pollTimer != Scheduler::kNoTimer) m_scheduler.cancel(m_pollTimer);
    if (m_connectTimer != Scheduler::kNoTimer) m_scheduler.cancel(m_connectTimer);
    // Abort an in-flight USB identity probe: close the probe port before the backends
    // are torn down.
    m_usbProbe.reset();
    if (m_restore) m_restore->cancel();
}

void ConnectionController::start()
{
    // Start on the Bluetooth backend by default; detection may switch it.
    useBluetoothBackend();
    schedulePoll();
    // Initial availability snapshot + auto-detection.
    refreshTransports();
}

void ConnectionController::finishStartup(bool bluetoothAvailable)
{
    m_transports.commitAvailability(false, bluetoothAvailable);
    // The first selection ran while the Bluetooth check was still in flight, so a Zowi
    // registered to Bluetooth may have been left on the USB fallback. Now that the
    // answer is known, re-run it so the registered transport wins.
    applyTransportSelection();
    m_situation = computeSituation();
}

void ConnectionController::log(LogLevel level, const std::string &text) const
{
    notify([&](ConnectionListener &l) { l.onLog(level, text); });
}

// --- Backends ---------------------------------------------------------------------

void ConnectionController::useBluetoothBackend()
{
    if (m_backend && m_backendKind == TransportKind::Bluetooth) return;
    m_backend = m_platform.createBluetoothBackend();
    m_backendKind = TransportKind::Bluetooth;
    wireBackend();
    setActiveTransport(TransportKind::Bluetooth);
}

void ConnectionController::useSerialBackend()
{
    if (!m_platform.hasSerial()) {
        useBluetoothBackend();
        return;
    }
    if (m_backend && m_backendKind == TransportKind::Usb) return;
    m_backend = m_platform.createSerialBackend(m_config.usbBaud, m_config.serialBootDelayMs);
    m_backendKind = TransportKind::Usb;
    wireBackend();
    setActiveTransport(TransportKind::Usb);
}

void ConnectionController::wireBackend()
{
    if (!m_backend) return;

    // A fresh backend starts with clean protocol framing: any partial frame left over
    // from the previous transport must not leak into the new connection's stream.
    m_link->setBackend(m_backend.get());
    m_link->resetParser();

    // Backend callbacks may come from any thread: they are queued to the scheduler's
    // thread and dropped if the controller is gone by then.
    std::weak_ptr<bool> alive = m_alive;
    auto queue = [this, alive](std::function<void()> task) {
        m_platform.post([alive, task = std::move(task)]() {
            const auto token = alive.lock();
            if (token && *token) task();
        });
    };

    m_backend->onDeviceFound([this, queue](const DeviceInfo &info) {
        const std::string name = info.name, address = info.address;
        queue([this, name, address]() {
            notify([&](ConnectionListener &l) { l.onDeviceDiscovered(name, address); });
        });
    });
    m_backend->onConnectionChanged([this, queue](bool connected) {
        queue([this, connected]() { handleConnectionChanged(connected); });
    });
    m_backend->onDataReceived([this, queue](const std::string &data) {
        queue([this, data]() { handleData(data); });
    });
    m_backend->onError([this, queue](const std::string &message) {
        queue([this, message]() { handleError(message); });
    });
    m_backend->onUnpairResult([this, queue](bool ok, const std::string &message) {
        queue([this, ok, message]() {
            notify([&](ConnectionListener &l) { l.onUnpairFinished(ok, message); });
        });
    });
    m_backend->onScanFinished([this, queue]() {
        queue([this]() {
            m_scanning = false;
            notify([](ConnectionListener &l) { l.onScanningChanged(); });
            notify([](ConnectionListener &l) { l.onScanFinished(); });
        });
    });
}

void ConnectionController::handleConnectionChanged(bool connected)
{
    m_silentRetryPending = false;
    const bool wasConnected = m_connected;
    m_connected = connected;
    // Put the address back BEFORE the listeners hear about the connection: one that
    // reads deviceAddress() right away (and maybe saves it) must not see it empty
    // (TB22: an empty address saved here erased the registration).
    bool addressRestored = false;
    // Whether a Zowi was registered BEFORE this link, read before the listeners run:
    // the USB wizard registers the robot as soon as it hears of the connection, and that
    // new registration must not be checked against a name it has not saved yet (TB23).
    // Its saved name too: with no name saved (a registration left half done) there is
    // nothing to compare with, and the default "Zowi" called the robot "another one".
    const bool registeredBefore = connected && !m_store.get(RegistrationStore::kAddress).empty();
    const std::string registeredName = registeredBefore ? m_store.get(RegistrationStore::kName) : std::string();
    if (connected) {
        if (m_backendKind == TransportKind::Usb && m_deviceAddress.empty()) {
            if (!m_transports.usbPort().empty())
                m_deviceAddress = m_transports.usbPort();
            else if (!m_transports.knownUsbPorts().empty())
                m_deviceAddress = m_transports.knownUsbPorts().front();
            addressRestored = !m_deviceAddress.empty();
        }
        // For Bluetooth, restore the address from the registered Zowi so it survives
        // a dropped link and the firmware-restore reconnect cycle.
        if (m_backendKind == TransportKind::Bluetooth && m_deviceAddress.empty()) {
            const std::string addr = m_store.get(RegistrationStore::kAddress);
            if (!addr.empty()) {
                m_deviceAddress = addr;
                addressRestored = true;
            }
        }
    }
    notify([&](ConnectionListener &l) { l.onConnectedChanged(connected); });
    // Each failed retry reports "not connected" again: log only real changes, so the
    // retries do not fill the log and their repeated warnings can be collapsed.
    if (connected || wasConnected)
        log(LogLevel::Info, "[conn] connected=" + boolText(connected) + " kind=" + transportName(m_backendKind)
            + " usbPort=" + m_transports.usbPort() + " deviceAddress=" + m_deviceAddress
            + " known=" + joined(m_transports.knownUsbPorts()));
    if (connected) {
        setConnecting(false);
        // A landed attempt clears the demo-after-timeout pin.
        m_connectRule.clearTimedOut();
        if (addressRestored)
            notify([](ConnectionListener &l) { l.onDeviceChanged(); });
        std::optional<std::string> verifyName;
        if (registeredBefore && !registeredName.empty() && m_backendKind == TransportKind::Usb)
            verifyName = registeredName;
        m_link->onConnected(verifyName);   // first identity request + poll
        if (!m_store.get(RegistrationStore::kAddress).empty() && !m_link->verifyPending())
            persistRegistrationTransport(m_backendKind);
    } else {
        setConnecting(false);
        // The link dropped while the app waited for the child's answer about the low battery:
        // the upload can no longer start, so end the restore with a failure instead of leaving
        // the question open. (Drops during the other phases are part of the sequence itself.)
        if (m_restore && m_restore->awaitingConfirm()) {
            m_restore->cancel();
            finishRestore(false);
            notify([](ConnectionListener &l) { l.onAwaitingBatteryConfirmChanged(); });
        }
        const bool hadAppId = !m_link->appId().empty();
        m_link->onDisconnected();   // stops the poll, clears name/battery/appId
        if (m_backendKind != TransportKind::Usb)
            m_deviceAddress.clear();
        if (hadAppId)
            notify([](ConnectionListener &l) { l.onAppIdChanged(); });
        notify([](ConnectionListener &l) { l.onDeviceChanged(); });
        notify([](ConnectionListener &l) { l.onBatteryChanged(); });
    }
    maybeEmitSituation();
}

void ConnectionController::handleData(const std::string &data)
{
    if (m_installer.isEnabled())
        m_installer.feed(data);
    else
        m_link->onData(data);
    log(LogLevel::Debug, "robot rx: " + trimmedCopy(data));
    notify([&](ConnectionListener &l) { l.onDataReceived(data); });
}

void ConnectionController::handleError(const std::string &message)
{
    m_silentRetryPending = false;
    // Silent demo-mode retries probe the saved address in the background; their
    // failures must not reach the UI error paths.
    if (m_connectRule.timedOut() && !m_connecting && !connected()) {
        log(LogLevel::Debug, "[conn] silent retry failed: " + message);
        return;
    }
    notify([&](ConnectionListener &l) { l.onError(ConnectionError::Backend, message); });
}

void ConnectionController::setActiveTransport(TransportKind t)
{
    if (m_activeTransport == t) return;
    m_activeTransport = t;
    notify([](ConnectionListener &l) { l.onActiveTransportChanged(); });
}

// --- Link (identity) --------------------------------------------------------------

void ConnectionController::wireLink()
{
    RobotLink::Callbacks cb;
    cb.nameChanged = [this]() { notify([](ConnectionListener &l) { l.onDeviceChanged(); }); };
    cb.appIdChanged = [this]() {
        notify([](ConnectionListener &l) { l.onAppIdChanged(); });
        // Remember which firmware this Zowi runs.
        if (m_store.writable())
            m_store.set(RegistrationStore::kAppId, m_link->appId());
    };
    cb.batteryChanged = [this]() { notify([](ConnectionListener &l) { l.onBatteryChanged(); }); };
    cb.lowBatteryDetected = [this](int level) {
        log(LogLevel::Info, "[battery] low: " + std::to_string(level) + "% (threshold "
            + std::to_string(lowBatteryThreshold()) + "%)");
        notify([&](ConnectionListener &l) { l.onLowBattery(level); });
    };
    cb.softwareAck = [this]() { notify([](ConnectionListener &l) { l.onSoftwareAck(); }); };
    cb.finalAck = [this]() { notify([](ConnectionListener &l) { l.onFinalAck(); }); };
    cb.identityChecked = [this](bool match) {
        if (match) {
            // The USB robot reports the registered Zowi's name. Keep the registered
            // address in sync (the port can change between sessions), but never
            // migrate the registered transport: it is bound to the registration
            // (docs/project/TRANSPORT_HOWTO.md).
            const TransportKind regT = transportFromString(
                m_store.writable() ? m_store.get(RegistrationStore::kTransport) : std::string());
            setUsbMismatch(false);
            if (regT != TransportKind::Bluetooth) {
                if (m_store.writable())
                    m_store.set(RegistrationStore::kAddress, m_deviceAddress);
                persistRegistrationTransport(TransportKind::Usb);
            }
        } else {
            // Remember who answered before the disconnect clears the identity. No
            // retry: only a replug or the user tries again.
            const std::string found = deviceName();
            log(LogLevel::Info, "[conn] USB identity mismatch: registered "
                + (m_store.writable() ? m_store.get(RegistrationStore::kName) : std::string())
                + " but " + found + " answered");
            setUsbMismatch(true, found);
            if (m_backend)
                m_backend->disconnect();
            notify([](ConnectionListener &l) { l.onUsbIdentityMismatch(); });
        }
    };
    m_link->setCallbacks(std::move(cb));
}

void ConnectionController::setDataPollingEnabled(bool enabled)
{
    m_link->setPollingEnabled(enabled);
}

// --- State ------------------------------------------------------------------------

bool ConnectionController::connected() const
{
    return m_backend && m_backend->isConnected();
}

int ConnectionController::battery() const
{
    const float b = m_link->battery();
    return b >= 0.0f ? static_cast<int>(std::round(b)) : -1;
}

int ConnectionController::lowBatteryThreshold() const
{
    return static_cast<int>(std::lround(m_link->lowBatteryThreshold()));
}

bool ConnectionController::usbZowiConfirmed() const
{
    return m_transports.usbZowiConfirmed(registration());
}

std::vector<std::string> ConnectionController::listUsbPorts() const
{
    return m_platform.listSerialPorts();
}

Registration ConnectionController::registration() const
{
    Registration reg;
    reg.address = m_store.get(RegistrationStore::kAddress);
    reg.transport = transportFromString(m_store.get(RegistrationStore::kTransport, ""));
    return reg;
}

LinkFlags ConnectionController::linkFlags() const
{
    LinkFlags f;
    f.connected = connected();
    f.connecting = m_connecting;
    f.timedOut = m_connectRule.timedOut();
    f.verifyPending = m_link->verifyPending();
    f.backendIsBluetooth = (m_backendKind == TransportKind::Bluetooth);
    f.backendIsUsb = (m_backendKind == TransportKind::Usb);
    return f;
}

ConnectionState ConnectionController::state() const
{
    ConnectionState s;
    s.situation = m_situation;
    s.connected = connected();
    s.connecting = m_connecting;
    s.scanning = m_scanning;
    s.deviceName = deviceName();
    s.deviceAddress = m_deviceAddress;
    s.appId = appId();
    s.battery = battery();
    s.batteryLow = batteryLow();
    s.lowBatteryThreshold = lowBatteryThreshold();
    s.transportPreference = m_transports.preference();
    s.activeTransport = m_activeTransport;
    s.bluetoothAvailable = m_transports.bluetoothAvailable();
    s.usbAvailable = m_transports.usbAvailable();
    s.usbZowiConfirmed = usbZowiConfirmed();
    s.usbMismatch = m_usbMismatch;
    s.usbMismatchName = m_usbMismatchName;
    s.restoring = m_restoring;
    s.awaitingBatteryConfirm = awaitingBatteryConfirm();
    s.startupConnect = m_startupConnect;
    s.startupConnectLocked = m_startupConnectLocked;
    return s;
}

std::string ConnectionController::stateJson() const
{
    const ConnectionState s = state();
    nlohmann::json j = {
        {"situation", situationKey(s.situation)},
        {"connected", s.connected},
        {"connecting", s.connecting},
        {"scanning", s.scanning},
        {"deviceName", s.deviceName},
        {"deviceAddress", s.deviceAddress},
        {"appId", s.appId},
        {"battery", s.battery},
        {"batteryLow", s.batteryLow},
        {"lowBatteryThreshold", s.lowBatteryThreshold},
        {"transportPreference", transportName(s.transportPreference)},
        {"activeTransport", transportName(s.activeTransport)},
        {"bluetoothAvailable", s.bluetoothAvailable},
        {"usbAvailable", s.usbAvailable},
        {"usbZowiConfirmed", s.usbZowiConfirmed},
        {"usbMismatch", s.usbMismatch},
        {"usbMismatchName", s.usbMismatchName},
        {"restoring", s.restoring},
        {"awaitingBatteryConfirm", s.awaitingBatteryConfirm},
        {"startupConnect", s.startupConnect},
        {"startupConnectLocked", s.startupConnectLocked},
    };
    // The robot's name and appId come from the wire and may hold bytes that are not
    // UTF-8: they are replaced (U+FFFD) instead of throwing.
    return j.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
}

// --- Connecting state and timeout -------------------------------------------------

void ConnectionController::setConnecting(bool value)
{
    if (m_connecting == value) return;
    m_connecting = value;
    if (value) {
        m_connectRule.begin(m_scheduler.nowMs());
        if (m_connectTimer != Scheduler::kNoTimer) m_scheduler.cancel(m_connectTimer);
        m_connectTimer = m_scheduler.schedule(m_config.connectTimeoutMs, [this]() {
            m_connectTimer = Scheduler::kNoTimer;
            onConnectTimeout();
        });
    } else {
        m_connectRule.cancel();
        if (m_connectTimer != Scheduler::kNoTimer) {
            m_scheduler.cancel(m_connectTimer);
            m_connectTimer = Scheduler::kNoTimer;
        }
    }
    notify([](ConnectionListener &l) { l.onConnectingChanged(); });
    maybeEmitSituation();
}

// A connection attempt outlived connect_timeout: cancel it and drop into Demo instead
// of showing "Connecting..." forever. The saved address is kept so pollTransports()
// keeps probing silently; when the robot answers, the normal flow resumes.
void ConnectionController::onConnectTimeout()
{
    if (!m_connecting) return;
    log(LogLevel::Info, "[conn] connect timeout after " + std::to_string(m_config.connectTimeoutMs)
        + " ms -> demo mode");
    m_connectRule.expire();   // pins the situation to Demo
    // Only Bluetooth owns async state here (pending socket, agent); the serial backend
    // fails synchronously inside connectUsb(), so there is nothing to clean up.
    if (m_backend && m_backendKind == TransportKind::Bluetooth)
        m_backend->disconnect();
    m_link->clearNameAndBattery();
    notify([](ConnectionListener &l) { l.onDeviceChanged(); });
    notify([](ConnectionListener &l) { l.onBatteryChanged(); });
    setConnecting(false);
}

void ConnectionController::setUsbMismatch(bool on, const std::string &name)
{
    if (m_usbMismatch == on && m_usbMismatchName == name) return;
    m_usbMismatch = on;
    m_usbMismatchName = on ? name : std::string();
    notify([](ConnectionListener &l) { l.onUsbMismatchChanged(); });
}

void ConnectionController::clearUsbMismatch()
{
    setUsbMismatch(false);
}

void ConnectionController::setDeviceName(const std::string &name)
{
    if (m_link->setName(name))
        notify([](ConnectionListener &l) { l.onDeviceChanged(); });
}

// --- Situation and start-up -------------------------------------------------------

Situation ConnectionController::computeSituation() const
{
    SituationInputs in;
    const std::string regTransport = m_store.get(RegistrationStore::kTransport, "");
    in.registered = !m_store.get(RegistrationStore::kAddress).empty();
    in.registeredTransport = transportFromString(regTransport);
    in.bluetoothAvailable = m_transports.bluetoothAvailable();
    in.usbAvailable = m_transports.usbAvailable();
    in.connected = connected();
    in.connecting = m_connecting;
    in.timedOut = m_connectRule.timedOut();
    in.awaitingConnect = m_awaitingConnect;
    log(LogLevel::Debug,
        "[situation] registered= " + boolText(in.registered)
        + " usb= " + boolText(in.usbAvailable) + " bt= " + boolText(in.bluetoothAvailable)
        + " connected= " + boolText(in.connected) + " connecting= " + boolText(in.connecting)
        + " timedOut= " + boolText(in.timedOut) + " regTransport= \"" + regTransport + "\"");
    return zowi::computeSituation(in);
}

void ConnectionController::maybeEmitSituation()
{
    const Situation next = computeSituation();
    if (next != m_situation) {
        m_situation = next;
        notify([](ConnectionListener &l) { l.onSituationChanged(); });
    }
}

void ConnectionController::configureStartup(bool definedBySystem, bool configValue)
{
    const std::string saved = m_store.writable()
            ? m_store.get(RegistrationStore::kStartupConnect) : std::string();
    m_startupConnectLocked = definedBySystem;
    m_startupConnect = resolveStartupConnect(definedBySystem, configValue, !saved.empty(), saved == "true");
    m_awaitingConnect = !m_startupConnect;
    notify([](ConnectionListener &l) { l.onStartupConnectChanged(); });
    maybeEmitSituation();
}

void ConnectionController::userDisconnect()
{
    disconnectFromDevice();
    m_awaitingConnect = true;   // no retries until the user asks to connect
    maybeEmitSituation();
}

void ConnectionController::setStartupConnect(bool on)
{
    if (m_startupConnectLocked || m_startupConnect == on) return;
    m_startupConnect = on;
    if (m_store.writable())
        m_store.set(RegistrationStore::kStartupConnect, on ? "true" : "false");
    notify([](ConnectionListener &l) { l.onStartupConnectChanged(); });
}

void ConnectionController::persistRegistrationTransport(TransportKind t)
{
    if (!m_store.writable()) return;
    if (t != TransportKind::Bluetooth && t != TransportKind::Usb) return;
    // The registered transport is bound to the registration: a reconnect on the other
    // transport must never migrate it. Only written when none is stored yet (legacy
    // session) or it already matches.
    if (!shouldPersistRegistrationTransport(transportFromString(m_store.get(RegistrationStore::kTransport)), t))
        return;
    m_store.set(RegistrationStore::kTransport, t == TransportKind::Usb ? kTransportUsb : kTransportBt);
    maybeEmitSituation();
}

// --- Transports -------------------------------------------------------------------

void ConnectionController::setTransportPreference(TransportKind t)
{
    if (!m_transports.setPreference(t)) return;
    notify([](ConnectionListener &l) { l.onTransportPreferenceChanged(); });
    if (m_store.writable()) {
        const char *s = (t == TransportKind::Usb) ? kTransportUsb
                      : (t == TransportKind::Bluetooth ? kTransportBt : "auto");
        m_store.set(RegistrationStore::kTransportPreference, s);
    }
    // Lightweight switch: update the backend/availability logic without a blocking
    // connect attempt (the pairing wizard drives the connection itself).
    refreshTransports();
}

void ConnectionController::refreshTransports()
{
    pollTransports();
    applyTransportSelection();
}

void ConnectionController::schedulePoll()
{
    m_pollTimer = m_scheduler.schedule(m_config.pollIntervalMs, [this]() {
        m_pollTimer = Scheduler::kNoTimer;
        pollTransports();
        schedulePoll();
    });
}

void ConnectionController::applyTransportSelection()
{
    // Auto prefers Bluetooth and uses USB only when there is no adapter, but a
    // registered Zowi's own transport wins (TransportManager::select).
    const TransportSelection sel = m_transports.select(registration(), linkFlags());
    if (sel.usbPort)
        m_transports.setUsbPort(*sel.usbPort);
    if (sel.useBackend) {
        if (*sel.useBackend == TransportKind::Usb) useSerialBackend();
        else useBluetoothBackend();
    }
    // Both present: the UI may advise unplugging the USB cable.
    if (sel.bothAvailable)
        notify([](ConnectionListener &l) { l.onBothTransportsAvailable(); });
}

void ConnectionController::pollTransports()
{
    // 1) USB port presence (cheap: does not open the port).
    const std::vector<std::string> ports = m_platform.listSerialPorts();
    const bool usbChanged = m_transports.updatePorts(ports);
    if (m_usbMismatch && ports.empty())
        setUsbMismatch(false);   // the other robot was unplugged

    {
        LinkFlags f = linkFlags();
        f.connected = m_connected;   // the hotplug checks use the last callback
        if (m_transports.shouldForceUsbDisconnect(f)) {
            log(LogLevel::Info, "[conn] USB port vanished while connected, forcing disconnect");
            m_backend->disconnect();
        }
        if (!m_awaitingConnect && m_transports.shouldAutoReconnectUsb(usbChanged, f)) {
            log(LogLevel::Info, "[conn] USB port reappeared, auto-reconnecting");
            connectUsb(m_transports.usbPort());
        }
    }

    const bool usbAvail = !ports.empty();
    // 2) Bluetooth adapter: the platform answers with its last known result and may
    // start a new background check (it can block for seconds on some machines).
    const bool btAvail = m_platform.bluetoothAdapterAvailable();

    const bool changed = m_transports.commitAvailability(usbChanged, btAvail);
    if (changed) {
        log(LogLevel::Info, "transports: usb= " + boolText(usbAvail) + " bt= " + boolText(btAvail)
            + " ports= " + joined(ports));
        notify([](ConnectionListener &l) { l.onTransportsChanged(); });
        if (usbAvail && btAvail)
            notify([](ConnectionListener &l) { l.onBothTransportsAvailable(); });
        // While idle, re-run the selection so the backend follows the registered Zowi's
        // transport; never while an attempt is live.
        if (TransportManager::shouldReapplySelection(linkFlags()))
            applyTransportSelection();
    }

    // Post-timeout recovery. Bluetooth: probe the saved address silently. USB: the
    // serial backend cannot reconnect on its own, so a newly seen port triggers a
    // fresh (visible) attempt.
    switch (m_transports.postTimeoutRecovery(usbChanged, m_deviceAddress.empty(),
                                             m_silentRetryPending, linkFlags())) {
    case RecoveryAction::SilentBluetoothRetry:
        m_silentRetryPending = true;
        log(LogLevel::Debug, "[conn] demo-mode silent retry -> " + m_deviceAddress);
        m_backend->connect(m_deviceAddress);
        break;
    case RecoveryAction::ReconnectUsb:
        log(LogLevel::Debug, "[conn] demo-mode USB re-plug -> reconnect");
        connectUsb();
        break;
    case RecoveryAction::None:
        break;
    }

    maybeEmitSituation();
}

void ConnectionController::startUsbProbe(const std::vector<std::string> &ports)
{
    if (!m_platform.hasSerial()) {
        setConnecting(false);
        notify([](ConnectionListener &l) { l.onError(ConnectionError::NoUsbRobot, std::string()); });
        return;
    }
    // One in-flight probe at a time: repeat calls are no-ops while it runs.
    if (m_usbProbe->active()) return;
    if (ports.empty()) {
        setConnecting(false);
        notify([](ConnectionListener &l) { l.onError(ConnectionError::NoUsbRobot, std::string()); });
        return;
    }
    m_usbProbe->start(ports, [this](const std::string &port) { finishUsbProbe(port); });
}

void ConnectionController::finishUsbProbe(std::string port)
{
    // The probe has already closed its port before calling back.
    if (port.empty()) {
        if (m_connecting) {
            setConnecting(false);
            notify([](ConnectionListener &l) { l.onError(ConnectionError::NoUsbRobot, std::string()); });
        }
        return;
    }
    // The connection watchdog may have fired while the probe was identifying the
    // robot: never connect back under a Demo situation; the poll retries later.
    if (!m_connecting) return;

    m_connectRule.clearTimedOut();
    if (m_backendKind != TransportKind::Usb) useSerialBackend();
    m_transports.setUsbPort(port);
    m_deviceAddress = port;
    // The serial backend opens the port synchronously and reports failure by return
    // value only, so handle it here (else connecting would last until the watchdog).
    if (!m_backend->connect(port)) {
        notify([](ConnectionListener &l) { l.onError(ConnectionError::UsbOpenFailed, std::string()); });
        setConnecting(false);
        return;
    }
    notify([](ConnectionListener &l) { l.onDeviceChanged(); });
}

// --- Connection actions -----------------------------------------------------------

void ConnectionController::startScan()
{
    if (!m_backend) return;
    // Scanning is a Bluetooth-only concept.
    if (m_backendKind != TransportKind::Bluetooth) useBluetoothBackend();
    m_scanning = true;
    notify([](ConnectionListener &l) { l.onScanningChanged(); });
    m_backend->startDiscovery();
}

void ConnectionController::stopScan()
{
    if (!m_backend) return;
    m_backend->stopDiscovery();
    m_scanning = false;
    notify([](ConnectionListener &l) { l.onScanningChanged(); });
}

void ConnectionController::connectToDevice(const std::string &address)
{
    if (address.empty()) return;
    m_awaitingConnect = false;   // leaves manual start-up Standby
    // A fresh attempt leaves demo-after-timeout and re-arms the watchdog.
    m_connectRule.clearTimedOut();
    if (m_backendKind != TransportKind::Bluetooth) useBluetoothBackend();
    m_deviceAddress = address;
    setConnecting(true);
    m_backend->connect(address);
    notify([](ConnectionListener &l) { l.onDeviceChanged(); });
}

void ConnectionController::connectUsb(const std::string &port)
{
    // "Connecting" first: with no known port the identification probe runs
    // asynchronously and the UI shows the wait meanwhile.
    m_awaitingConnect = false;   // leaves manual start-up Standby
    setConnecting(true);
    std::string target = port;
    if (target.empty()) target = m_transports.usbPort();
    if (target.empty()) {
        // Snapshot: the probe may change the list while it runs.
        const std::vector<std::string> ports = m_transports.knownUsbPorts();
        startUsbProbe(ports);
        return;
    }
    m_connectRule.clearTimedOut();
    if (m_backendKind != TransportKind::Usb) useSerialBackend();
    m_transports.setUsbPort(target);
    m_deviceAddress = target;
    if (!m_backend->connect(target)) {
        notify([](ConnectionListener &l) { l.onError(ConnectionError::UsbOpenFailed, std::string()); });
        setConnecting(false);
        return;
    }
    notify([](ConnectionListener &l) { l.onDeviceChanged(); });
}

void ConnectionController::disconnectFromDevice()
{
    if (!m_backend) return;
    m_backend->disconnect();
    setConnecting(false);
    m_deviceAddress.clear();
    const bool hadAppId = !m_link->appId().empty();
    m_link->clearNameAndAppId();
    if (hadAppId)
        notify([](ConnectionListener &l) { l.onAppIdChanged(); });
    notify([](ConnectionListener &l) { l.onDeviceChanged(); });
}

void ConnectionController::unpairDevice(const std::string &address)
{
    if (!m_backend || address.empty()) return;
    m_backend->unpair(address);
}

void ConnectionController::sendData(const std::string &data)
{
    if (!m_backend) return;
    log(LogLevel::Debug, "robot tx: " + trimmedCopy(data));
    m_backend->send(data);
}

// --- Firmware restore -------------------------------------------------------------

void ConnectionController::setupRestore()
{
    FirmwareRestore::Env env;
    env.batteryLevel = [this]() { return m_link->battery(); };
    env.isLowBattery = [this](float level) { return m_link->isLow(level); };
    env.simulateLowBattery = [this]() { return m_config.simulateLowBattery; };
    // Route incoming bytes to the installer (and stop identity polling) before any
    // reconnect/reset work, so no control polling frames reach the bootloader window.
    env.armInstaller = [this]() { m_installer.enable(); };
    env.releaseInstaller = [this]() { m_installer.clear(); };
    env.disconnect = [this]() { m_backend->disconnect(); };
    env.setAutoReconnect = [this](bool on, int intervalMs) {
        if (on) m_backend->setAutoReconnect(true, intervalMs);
        else m_backend->setAutoReconnect(false);
    };
    env.connect = [this](const std::string &target) { return m_backend->connect(target); };
    env.isConnected = [this]() { return m_backend->isConnected(); };
    if (m_platform.hasSerial()) {
        env.setBootloaderLink = [this]() {
            if (m_backend && m_backendKind == TransportKind::Usb)
                m_platform.setBootloaderLink(*m_backend, m_config.usbBootloaderBaud);
        };
        env.setRunningBaud = [this]() {
            if (m_backend && m_backendKind == TransportKind::Usb)
                m_platform.setRunningBaud(*m_backend, m_config.usbBaud);
        };
        env.pulseReset = [this]() {
            if (m_backend && m_backendKind == TransportKind::Usb)
                m_platform.pulseReset(*m_backend);
        };
    }
    env.upload = [this](const std::function<void(int, std::size_t, std::size_t)> &progress) {
        return m_installer.upload(
            m_restoreLocalPath, "stk",
            [this](const std::vector<uint8_t> &data) -> bool {
                return m_backend && m_backend->send(std::string(data.begin(), data.end()));
            },
            [this]() { m_platform.pumpEvents(); },
            progress);
    };
    env.reconnectRunning = [this](const std::string &target) {
        m_deviceAddress = target;
        connectUsb(m_deviceAddress);
    };
    m_restore = std::make_unique<FirmwareRestore>(m_scheduler, std::move(env));
}

std::string ConnectionController::restoreTarget() const
{
    // Reconnecting clears the backend's cached address. For USB the address is the
    // port, cleared on every reconnect, so fall back to the known USB port.
    std::string target = m_deviceAddress;
    if (target.empty() && m_backendKind == TransportKind::Usb) {
        target = m_transports.usbPort();
        if (target.empty() && !m_transports.knownUsbPorts().empty())
            target = m_transports.knownUsbPorts().front();
    }
    return target;
}

RestoreCheck ConnectionController::checkRestore(const std::string &firmwarePath) const
{
    if (m_restore->active()) {
        log(LogLevel::Warning, "[restore] a restore is already running; ignoring the request");
        return RestoreCheck::AlreadyRunning;
    }
    if (firmwarePath.empty()) return RestoreCheck::EmptyPath;
    if (!m_backend || !m_backend->isConnected()) return RestoreCheck::NotConnected;
    if (restoreTarget().empty()) return RestoreCheck::NoTarget;
    return RestoreCheck::Ok;
}

void ConnectionController::startRestore(const std::string &localHexPath, bool batteryAcknowledged)
{
    const std::string target = restoreTarget();
    setRestoring(true);
    notify([](ConnectionListener &l) { l.onRestoreStarted(); });
    m_restoreLocalPath = localHexPath;

    FirmwareRestore::Callbacks cb;
    cb.batteryLow = [this](float level) {
        notify([](ConnectionListener &l) { l.onAwaitingBatteryConfirmChanged(); });
        notify([&](ConnectionListener &l) { l.onRestoreBatteryLow(level); });
    };
    cb.progress = [this](int percent, std::size_t written, std::size_t total) {
        notify([&](ConnectionListener &l) {
            l.onRestoreProgress(percent, static_cast<int>(written), static_cast<int>(total));
        });
    };
    cb.interrupted = [this]() {
        notify([](ConnectionListener &l) { l.onRestoreInterrupted(); });
    };
    cb.finished = [this](bool success) {
        notify([](ConnectionListener &l) { l.onAwaitingBatteryConfirmChanged(); });
        finishRestore(success);
    };
    m_restore->start(target, m_backendKind == TransportKind::Usb, std::move(cb), batteryAcknowledged);
}

void ConnectionController::failRestore(RestoreResult result, const std::string &detail)
{
    // Leave the "restoring" state even when the upload was never reached.
    setRestoring(true);
    setRestoring(false);
    notify([&](ConnectionListener &l) { l.onRestoreFinished(false, result, detail); });
}

void ConnectionController::confirmRestoreBattery(bool proceed)
{
    if (!m_restore->awaitingConfirm()) return;
    // The restore clears its "awaiting" flag first, so the state is already false
    // when the event goes out.
    m_restore->confirmBattery(proceed);
    notify([](ConnectionListener &l) { l.onAwaitingBatteryConfirmChanged(); });
}

void ConnectionController::setRestoring(bool value)
{
    if (m_restoring == value) return;
    m_restoring = value;
    notify([](ConnectionListener &l) { l.onRestoringChanged(); });
}

void ConnectionController::finishRestore(bool success)
{
    m_restoreLocalPath.clear();
    setRestoring(false);
    notify([&](ConnectionListener &l) {
        l.onRestoreFinished(success, success ? RestoreResult::Success : RestoreResult::Failed, std::string());
    });
}

} // namespace zowi
