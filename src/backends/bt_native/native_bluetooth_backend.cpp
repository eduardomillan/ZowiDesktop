#include "native_bluetooth_backend.h"

#include <zowi/connection_rules.h>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Devices.Bluetooth.h>
#include <winrt/Windows.Devices.Bluetooth.Rfcomm.h>
#include <winrt/Windows.Devices.Enumeration.h>
#include <winrt/Windows.Devices.SerialCommunication.h>
#include <winrt/Windows.Networking.Sockets.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Devices.Radios.h>

#include <QDebug>
#include <QString>
#include <memory>
#include <regex>
#include <condition_variable>
#include <windows.h>

#pragma comment(lib, "runtimeobject.lib")

#define BT_LOG(msg) do { QString log_msg = QStringLiteral("[bt_native] ") + QString::fromUtf8(std::string(msg).c_str()); qDebug().noquote() << log_msg; } while(0)
#define BT_ERR(msg) do { QString log_msg = QStringLiteral("[bt_native] ") + QString::fromUtf8(std::string(msg).c_str()); qWarning().noquote() << log_msg; } while(0)

namespace winrt {
using namespace ::winrt::Windows::Foundation;
using namespace ::winrt::Windows::Devices::Bluetooth;
using namespace ::winrt::Windows::Devices::Bluetooth::Rfcomm;
using namespace ::winrt::Windows::Devices::Enumeration;
using namespace ::winrt::Windows::Devices::SerialCommunication;
using namespace ::winrt::Windows::Networking::Sockets;
using namespace ::winrt::Windows::Storage::Streams;
}

// Bring winrt aliases into file scope for use in zowi:: member definitions.
using winrt::BluetoothDevice;
using winrt::BluetoothCacheMode;
using winrt::BluetoothError;
using winrt::DeviceInformation;
using winrt::DevicePairingKinds;
using winrt::DevicePairingProtectionLevel;
using winrt::DevicePairingResultStatus;
using winrt::DeviceUnpairingResultStatus;
using winrt::InputStreamOptions;
using winrt::RfcommDeviceService;
using winrt::SerialDevice;
using winrt::StreamSocket;
using winrt::SocketQualityOfService;
using winrt::DataWriter;
using winrt::DataReader;

namespace {

constexpr winrt::guid SPP_SERVICE_UUID{
    0x00001101, 0x0000, 0x1000, {0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB}};

// Result carrier for the bounded adapter-presence check (see
// NativeBluetoothBackend::hasAdapter). Shared with the detached worker thread.
struct AdapterCheckState {
    std::atomic<bool> result{false};
    std::atomic<bool> done{false};
};

// Max time (ms) to wait for the WinRT adapter queries before assuming none.
constexpr std::chrono::milliseconds kAdapterCheckTimeoutMs{2000};

std::string toColonAddr(const std::string &dashes) {
    std::string r = dashes;
    for (auto &c : r) if (c == '-') c = ':';
    return r;
}

std::string toDashAddr(const std::string &colons) {
    std::string r = colons;
    for (auto &c : r) if (c == ':') c = '-';
    return r;
}

std::string extractBtAddress(const winrt::hstring &deviceId) {
    auto s = winrt::to_string(deviceId);
    // Formato: Bluetooth#Bluetooth<adapter_addr>-<device_addr>
    // Ejemplo: Bluetooth#Bluetooth00:1a:7d:da:71:13-c0:84:7d:aa:77:4d
    // Extraer la segunda dirección MAC (dispositivo remoto)
    std::regex re(R"(Bluetooth#Bluetooth[\dA-Fa-f:]+-([\dA-Fa-f:]{17}))");
    std::smatch m;
    if (std::regex_search(s, m, re) && m.size() >= 2)
        return m[1].str();
    return {};
}

} // namespace

namespace zowi {

struct NativeBluetoothBackend::Impl {
    // SerialDevice path (preferred for SPP)
    winrt::Windows::Devices::SerialCommunication::SerialDevice serialDevice{nullptr};
    // StreamSocket fallback (when SerialDevice unavailable)
    winrt::StreamSocket socket{nullptr};
    winrt::DataWriter writer{nullptr};
    winrt::DataReader reader{nullptr};
};

namespace {

// Read errors that mean the remote end is gone (the robot was switched off or
// left range). Any other SerialDevice read error is treated as "no data yet".
bool isLinkGoneError(winrt::hresult code) {
    switch (static_cast<uint32_t>(code)) {
    case 0x8007048F:   // ERROR_DEVICE_NOT_CONNECTED
    case 0x80070037:   // ERROR_DEV_NOT_EXIST
    case 0x8007001F:   // ERROR_GEN_FAILURE
        return true;
    default:
        return false;
    }
}

std::string hexCode(winrt::hresult code) {
    char buf[16];
    snprintf(buf, sizeof(buf), "0x%08X", static_cast<uint32_t>(code));
    return buf;
}

// How long disconnect() waits for queued bytes (e.g. a "stop" sent just
// before) to leave, while the link is still up.
constexpr std::chrono::milliseconds kFlushOnDisconnect{1000};

} // namespace

NativeBluetoothBackend::NativeBluetoothBackend()
    : m_impl(std::make_unique<Impl>()) {
    m_writeThread = std::thread(&NativeBluetoothBackend::writeLoop, this);
}

NativeBluetoothBackend::~NativeBluetoothBackend() {
    m_autoReconnect = false;
    m_stopReconnect = true;
    m_reconnectCv.notify_all();
    if (m_reconnectThread.joinable())
        m_reconnectThread.join();
    stopDiscovery();
    stopReceiveLoop();
    disconnect();
    {
        std::lock_guard<std::mutex> lock(m_writeMutex);
        m_writeStop = true;
    }
    m_writeCv.notify_all();
    if (m_writeThread.joinable())
        m_writeThread.join();
}

bool NativeBluetoothBackend::init() { return true; }

bool NativeBluetoothBackend::hasAdapter() {
    // The WinRT queries below (.get() on async operations) can block for
    // several seconds when no Bluetooth radio is present. Run them on a
    // detached worker and bound the wait so callers (e.g. transport polling)
    // never stall waiting for the platform stack.
    auto state = std::make_shared<AdapterCheckState>();
    std::thread([state]() {
        try {
            auto adapters = winrt::DeviceInformation::FindAllAsync(
                winrt::Windows::Devices::Bluetooth::BluetoothAdapter::GetDeviceSelector()).get();
            if (adapters.Size() == 0) {
                state->result = false;
                state->done = true;
                return;
            }
            try {
                auto radios = winrt::Windows::Devices::Radios::Radio::GetRadiosAsync().get();
                bool sawBtRadio = false;
                for (uint32_t i = 0; i < radios.Size(); ++i) {
                    auto radio = radios.GetAt(i);
                    if (radio.Kind() != winrt::Windows::Devices::Radios::RadioKind::Bluetooth)
                        continue;
                    sawBtRadio = true;
                    if (radio.State() == winrt::Windows::Devices::Radios::RadioState::On) {
                        state->result = true;
                        state->done = true;
                        return;
                    }
                }
                if (sawBtRadio) {
                    state->result = false;
                    state->done = true;
                    return;
                }
            } catch (...) {
            }
            state->result = true;
            state->done = true;
        } catch (...) {
            state->result = false;
            state->done = true;
        }
    }).detach();

    auto deadline = std::chrono::steady_clock::now() + kAdapterCheckTimeoutMs;
    while (!state->done.load() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return state->done.load() ? state->result.load() : false;
}

bool NativeBluetoothBackend::isAdapterAvailable() const {
    return hasAdapter();
}

void NativeBluetoothBackend::startDiscovery() {
    try {
        BT_LOG("Starting device discovery with DeviceWatcher...");
        
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_discoveredAddrs.clear();
            m_discoveredNames.clear();
            m_discoveredDevices.clear();
        }
        
        winrt::hstring selector = winrt::Windows::Devices::Bluetooth::BluetoothDevice::GetDeviceSelectorFromPairingState(false);
        
        m_watcher = winrt::DeviceInformation::CreateWatcher(selector);
        
        m_addedToken = m_watcher.Added([this](auto const& sender, auto const& deviceInfo) {
            onDeviceAdded(sender, deviceInfo);
        });
        
        m_updatedToken = m_watcher.Updated([this](auto const& sender, auto const& deviceInfoUpdate) {
            onDeviceUpdated(sender, deviceInfoUpdate);
        });
        
        m_removedToken = m_watcher.Removed([this](auto const& sender, auto const& deviceInfoUpdate) {
            onDeviceRemoved(sender, deviceInfoUpdate);
        });
        
        m_completedToken = m_watcher.EnumerationCompleted([this](auto const& sender, auto const& e) {
            onEnumerationCompleted(sender, e);
        });
        
        m_discovering = true;
        
        m_watcher.Start();
        
        BT_LOG("DeviceWatcher started successfully");
        
    } catch (const winrt::hresult_error &e) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_lastError = winrt::to_string(e.message());
        BT_ERR("Discovery error: " + m_lastError);
        if (m_onError) m_onError(m_lastError);
    } catch (...) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_lastError = "Discovery failed";
        BT_ERR("Discovery failed with unknown error");
        if (m_onError) m_onError(m_lastError);
    }
}

void NativeBluetoothBackend::stopDiscovery() {
    BT_LOG("Stopping device discovery...");
    
    m_discovering = false;
    
    if (m_watcher) {
        try {
            m_watcher.Stop();
            
            m_watcher.Added(m_addedToken);
            m_watcher.Updated(m_updatedToken);
            m_watcher.Removed(m_removedToken);
            m_watcher.EnumerationCompleted(m_completedToken);
            
            m_watcher = nullptr;
            
            BT_LOG("DeviceWatcher stopped successfully");
        } catch (...) {
            BT_ERR("Error stopping DeviceWatcher");
        }
    }
    
    if (m_onScanFinished) m_onScanFinished();
}

void NativeBluetoothBackend::onDeviceAdded(
    winrt::Windows::Devices::Enumeration::DeviceWatcher const& sender,
    winrt::Windows::Devices::Enumeration::DeviceInformation const& deviceInfo) {
    
    try {
        auto deviceId = winrt::to_string(deviceInfo.Id());
        BT_LOG("Device added - ID: " + deviceId);
        BT_LOG("Device added - Name: " + winrt::to_string(deviceInfo.Name()));
        
        auto addr = extractBtAddress(deviceInfo.Id());
        if (addr.empty()) {
            BT_ERR("Device added with no valid address, skipping");
            return;
        }

        std::string name = winrt::to_string(deviceInfo.Name());
        if (name.empty()) name = "(unknown)";
        for (auto &c : name) {
            if (c < 0x20 || c > 0x7E) { c = '?'; }
        }

        BT_LOG("Device added: " + name + " address: " + addr + 
               " paired: " + (deviceInfo.Pairing().IsPaired() ? "true" : "false"));

        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_discoveredAddrs.push_back(addr);
            m_discoveredNames.push_back(name);
            m_discoveredDevices.insert_or_assign(addr, deviceInfo);
        }

        DeviceInfo info;
        info.name = name;
        info.address = addr;
        if (m_onDevice) m_onDevice(info);
        
    } catch (...) {
        BT_ERR("Error in onDeviceAdded");
    }
}

void NativeBluetoothBackend::onDeviceUpdated(
    winrt::Windows::Devices::Enumeration::DeviceWatcher const& sender,
    winrt::Windows::Devices::Enumeration::DeviceInformationUpdate const& deviceInfoUpdate) {
    
    try {
        auto addr = extractBtAddress(deviceInfoUpdate.Id());
        if (addr.empty()) return;

        BT_LOG("Device updated: " + addr);
        
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_discoveredDevices.find(addr);
        if (it != m_discoveredDevices.end()) {
            auto updatedInfo = winrt::DeviceInformation::CreateFromIdAsync(deviceInfoUpdate.Id()).get();
            it->second = updatedInfo;
        }
    } catch (...) {
        BT_ERR("Error in onDeviceUpdated");
    }
}

void NativeBluetoothBackend::onDeviceRemoved(
    winrt::Windows::Devices::Enumeration::DeviceWatcher const& sender,
    winrt::Windows::Devices::Enumeration::DeviceInformationUpdate const& deviceInfoUpdate) {
    
    try {
        auto addr = extractBtAddress(deviceInfoUpdate.Id());
        if (addr.empty()) return;

        BT_LOG("Device removed: " + addr);
        
        std::lock_guard<std::mutex> lock(m_mutex);
        m_discoveredDevices.erase(addr);
        
        for (size_t i = 0; i < m_discoveredAddrs.size(); ++i) {
            if (m_discoveredAddrs[i] == addr) {
                m_discoveredAddrs.erase(m_discoveredAddrs.begin() + i);
                m_discoveredNames.erase(m_discoveredNames.begin() + i);
                break;
            }
        }
    } catch (...) {
        BT_ERR("Error in onDeviceRemoved");
    }
}

void NativeBluetoothBackend::onEnumerationCompleted(
    winrt::Windows::Devices::Enumeration::DeviceWatcher const& sender,
    winrt::Windows::Foundation::IInspectable const& e) {
    
    BT_LOG("Device enumeration completed");
    m_discovering = false;
    
    if (m_onScanFinished) m_onScanFinished();
}

// ── Resolve DeviceInformation by MAC address ───────────────────
winrt::Windows::Devices::Enumeration::DeviceInformation
NativeBluetoothBackend::resolveDeviceByAddress(const std::string &address)
{
    // 1) Check in-memory discovered map first
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_discoveredDevices.find(address);
        if (it != m_discoveredDevices.end()) return it->second;
    }

    // 2) Enumerate all Bluetooth devices and match by MAC
    BT_LOG("Resolving device by MAC: " + address);
    auto selector = BluetoothDevice::GetDeviceSelector();
    auto devices = DeviceInformation::FindAllAsync(selector).get();
    for (uint32_t i = 0; i < devices.Size(); ++i) {
        auto dev = devices.GetAt(i);
        if (extractBtAddress(dev.Id()) == address) {
            BT_LOG("Resolved device, ID: " + winrt::to_string(dev.Id()));
            return dev;
        }
    }
    return nullptr;
}

// ── Pair device with PIN "1234" ───────────────────────────────
bool NativeBluetoothBackend::ensurePaired(
    winrt::Windows::Devices::Enumeration::DeviceInformation &devInfo)
{
    devInfo = winrt::DeviceInformation::CreateFromIdAsync(devInfo.Id()).get();

    if (devInfo.Pairing().IsPaired()) {
        BT_LOG("Device already paired");
        return true;
    }

    BT_LOG("Device not paired, attempting auto-pair with PIN 1234...");
    auto customPairing = devInfo.Pairing().Custom();

    auto token = customPairing.PairingRequested(
        [](auto const&, auto const& args) {
            BT_LOG("Pairing requested, providing PIN 1234");
            args.Accept(L"1234");
        });

    auto result = customPairing.PairAsync(
        DevicePairingKinds::ProvidePin,
        DevicePairingProtectionLevel::None
    ).get();

    customPairing.PairingRequested(token);

    BT_LOG("Pairing result: " + std::to_string(static_cast<int>(result.Status())));

    if (result.Status() != DevicePairingResultStatus::Paired) {
        m_lastError = "Auto-pairing failed";
        BT_ERR(m_lastError);
        if (m_onError) m_onError(m_lastError);
        return false;
    }

    devInfo = winrt::DeviceInformation::CreateFromIdAsync(devInfo.Id()).get();
    BT_LOG("Pairing successful");
    return true;
}

// ── Try opening via SerialDevice (virtual COM port) ────────────
bool NativeBluetoothBackend::connectSerialDevice(const std::string &address)
{
    BT_LOG("Trying SerialDevice path for " + address);

    auto selector = winrt::Windows::Devices::SerialCommunication::SerialDevice::GetDeviceSelector();
    auto serialDevices = DeviceInformation::FindAllAsync(selector).get();
    BT_LOG("Found " + std::to_string(serialDevices.Size()) + " serial devices");

    DeviceInformation serialDevInfo{nullptr};
    std::string dashAddr = toDashAddr(address);
    std::string upperDash = dashAddr;
    for (auto &c : upperDash) c = static_cast<char>(::toupper(static_cast<unsigned char>(c)));

    for (uint32_t i = 0; i < serialDevices.Size(); ++i) {
        auto dev = serialDevices.GetAt(i);
        auto id = winrt::to_string(dev.Id());
        BT_LOG("  Serial device " + std::to_string(i) + ": " + id);

        // SerialDevice IDs look like:
        //   SWD\DEVICE\VID_0000&PID_0000\BTDEVICE_B4_9D_0B_33_8B_C6
        // or contain the MAC in various formats. Check case-insensitively.
        std::string upperId = id;
        for (auto &c : upperId) c = static_cast<char>(::toupper(static_cast<unsigned char>(c)));

        // Match MAC in dash format: B4-9D-0B-33-8B-C6
        std::string macDash = upperDash;
        if (upperId.find(macDash) != std::string::npos) {
            serialDevInfo = dev;
            BT_LOG("  -> matched by dash MAC");
            break;
        }

        // Match MAC in underscore format: B4_9D_0B_33_8B_C6
        std::string macUnderscore = upperDash;
        for (auto &c : macUnderscore) if (c == '-') c = '_';
        if (upperId.find(macUnderscore) != std::string::npos) {
            serialDevInfo = dev;
            BT_LOG("  -> matched by underscore MAC");
            break;
        }

        // Match MAC in colon format: B4:9D:0B:33:8B:C6
        std::string macColon = toColonAddr(address);
        std::string upperColon = macColon;
        for (auto &c : upperColon) c = static_cast<char>(::toupper(static_cast<unsigned char>(c)));
        if (upperId.find(upperColon) != std::string::npos) {
            serialDevInfo = dev;
            BT_LOG("  -> matched by colon MAC");
            break;
        }

        // Match raw hex MAC (no separators): B49D0B338BC6
        std::string macRaw;
        for (auto &c : upperDash) if (c != '-') macRaw += c;
        if (upperId.find(macRaw) != std::string::npos) {
            serialDevInfo = dev;
            BT_LOG("  -> matched by raw hex MAC");
            break;
        }
    }

    if (!serialDevInfo) {
        BT_ERR("No matching serial device found for this MAC");
        return false;
    }

    auto serialDevice = winrt::Windows::Devices::SerialCommunication::SerialDevice::FromIdAsync(
        serialDevInfo.Id()).get();

    if (!serialDevice) {
        BT_ERR("SerialDevice::FromIdAsync returned null (permission issue?)");
        return false;
    }

    // Configure serial parameters for HC-05
    serialDevice.BaudRate(9600);
    serialDevice.DataBits(8);
    serialDevice.Parity(winrt::Windows::Devices::SerialCommunication::SerialParity::None);
    serialDevice.StopBits(winrt::Windows::Devices::SerialCommunication::SerialStopBitCount::One);
    serialDevice.Handshake(winrt::Windows::Devices::SerialCommunication::SerialHandshake::None);

    // ReadTimeout: LoadAsync will throw after this duration if no data arrives.
    // Unlike CancellationToken, this does NOT destroy the socket/connection.
    serialDevice.ReadTimeout(std::chrono::milliseconds(500));
    serialDevice.WriteTimeout(std::chrono::seconds(5));

    BT_LOG("SerialDevice opened, baud=" + std::to_string(serialDevice.BaudRate()));

    // Close any existing connection
    closeStreams();

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_impl->serialDevice = serialDevice;
        m_impl->writer = DataWriter(serialDevice.OutputStream());
        m_impl->reader = DataReader(serialDevice.InputStream());
        m_impl->reader.InputStreamOptions(InputStreamOptions::Partial);
    }

    m_deviceAddress = address;
    m_connected = true;

    BT_LOG("SerialDevice connection successful, starting receive loop...");
    if (m_onConnect) m_onConnect(true);
    startReceiveLoop();
    return true;
}

// ── Fallback: connect via StreamSocket + RFCOMM ────────────────
bool NativeBluetoothBackend::connectStreamSocket(const std::string &address,
                                                  winrt::Windows::Devices::Enumeration::DeviceInformation devInfo)
{
    BT_LOG("Trying StreamSocket path for " + address);

    auto btDevice = BluetoothDevice::FromIdAsync(devInfo.Id()).get();
    auto servicesResult = btDevice.GetRfcommServicesAsync(BluetoothCacheMode::Uncached).get();

    if (servicesResult.Error() != BluetoothError::Success) {
        BT_ERR("RFCOMM service discovery failed, error: " +
               std::to_string(static_cast<int>(servicesResult.Error())));
        m_lastError = "No RFCOMM services found";
        if (m_onError) m_onError(m_lastError);
        return false;
    }

    BT_LOG("Found " + std::to_string(servicesResult.Services().Size()) + " RFCOMM services");

    RfcommDeviceService sppService{nullptr};
    auto services = servicesResult.Services();
    for (uint32_t i = 0; i < services.Size(); ++i) {
        auto service = services.GetAt(i);
        auto uuid = service.ServiceId().Uuid();

        char uuid_str[64];
        snprintf(uuid_str, sizeof(uuid_str),
            "{%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x}",
            uuid.Data1, uuid.Data2, uuid.Data3,
            uuid.Data4[0], uuid.Data4[1], uuid.Data4[2], uuid.Data4[3],
            uuid.Data4[4], uuid.Data4[5], uuid.Data4[6], uuid.Data4[7]);

        BT_LOG("Service " + std::to_string(i) + " UUID: " + uuid_str);

        if (service.ServiceId().Uuid() == SPP_SERVICE_UUID) {
            sppService = service;
            BT_LOG("Found SPP service");
            break;
        }
    }

    if (!sppService) {
        BT_ERR("SPP service not found on device");
        m_lastError = "SPP service not found on device";
        if (m_onError) m_onError(m_lastError);
        return false;
    }

    closeStreams();

    StreamSocket socket;
    socket.Control().QualityOfService(SocketQualityOfService::LowLatency);

    BT_LOG("Connecting StreamSocket to SPP service...");
    socket.ConnectAsync(
        sppService.ConnectionHostName(),
        sppService.ConnectionServiceName()).get();

    BT_LOG("StreamSocket connected, waiting 2s for init...");
    std::this_thread::sleep_for(std::chrono::milliseconds(2000));

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_impl->socket = socket;
        m_impl->writer = DataWriter(socket.OutputStream());
        m_impl->reader = DataReader(socket.InputStream());
        m_impl->reader.InputStreamOptions(InputStreamOptions::Partial);
    }

    BT_LOG("Writer and Reader created");
    BT_LOG("  Local:  " + winrt::to_string(socket.Information().LocalAddress().CanonicalName()));
    BT_LOG("  Remote: " + winrt::to_string(socket.Information().RemoteAddress().CanonicalName()));

    m_deviceAddress = address;
    m_connected = true;

    BT_LOG("StreamSocket connection successful, starting receive loop...");
    if (m_onConnect) m_onConnect(true);
    startReceiveLoop();
    return true;
}

// ── Close existing writer/reader/socket/serialDevice ───────────
void NativeBluetoothBackend::closeStreams()
{
    // Take the handles under the lock (the write thread copies the writer under
    // it), then close them outside it: closing aborts a pending write.
    winrt::DataWriter writer{nullptr};
    winrt::DataReader reader{nullptr};
    winrt::StreamSocket socket{nullptr};
    SerialDevice serialDevice{nullptr};
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::swap(writer, m_impl->writer);
        std::swap(reader, m_impl->reader);
        std::swap(socket, m_impl->socket);
        std::swap(serialDevice, m_impl->serialDevice);
    }
    try { if (writer) { writer.DetachStream(); writer.Close(); } } catch (...) {}
    try { if (reader) { reader.DetachStream(); reader.Close(); } } catch (...) {}
    try { if (socket) socket.Close(); } catch (...) {}
    try { if (serialDevice) serialDevice.Close(); } catch (...) {}
}

// ── Main connect entry point ───────────────────────────────────
bool NativeBluetoothBackend::connect(const std::string &address) {
    // A connect from the caller replaces the reconnect loop.
    m_stopReconnect = true;
    m_reconnectCv.notify_all();

    // One attempt at a time. If the reconnect loop is already trying, do not wait
    // for it (that would block the caller, the GUI thread, for seconds): its
    // result arrives through onConnectionChanged / onError like ours would.
    std::unique_lock<std::mutex> busy(m_connectMutex, std::try_to_lock);
    if (!busy.owns_lock()) {
        BT_LOG("Connect to " + address + " skipped: an attempt is already running");
        return true;
    }
    return connectLocked(address);
}

bool NativeBluetoothBackend::connectLocked(const std::string &address) {
    // Tear down what is left of a previous link without reporting it: the
    // receive thread must be joined before a new one starts.
    m_connected = false;
    stopReceiveLoop();
    clearWriteQueue();
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_reconnectAddress = address;
    }

    try {
        BT_LOG("=== Connecting to " + address + " ===");

        // 1. Resolve DeviceInformation
        auto devInfo = resolveDeviceByAddress(address);
        if (!devInfo) {
            BT_ERR("Device not found");
            m_lastError = "Device not found. Make sure it is powered on and in range.";
            if (m_onError) m_onError(m_lastError);
            return false;
        }

        BT_LOG("Device ID: " + winrt::to_string(devInfo.Id()));
        BT_LOG("IsPaired: " + std::string(devInfo.Pairing().IsPaired() ? "true" : "false"));

        // 2. Pair if needed
        if (!devInfo.Pairing().IsPaired()) {
            if (!ensurePaired(devInfo))
                return false;
        }

        // 3. Primary path: SerialDevice (virtual COM port)
        //    After pairing, Windows creates a virtual COM port for SPP devices.
        //    SerialDevice has proper ReadTimeout that does NOT destroy the
        //    connection, unlike StreamSocket CancellationToken behavior.
        if (connectSerialDevice(address))
            return true;

        BT_LOG("SerialDevice unavailable, falling back to StreamSocket...");

        // 4. Fallback: StreamSocket + RFCOMM
        //    Known to be unreliable with HC-05/HC-06 modules but may work on
        //    some systems where the SerialDevice path isn't available.
        if (connectStreamSocket(address, devInfo))
            return true;

        // Both paths failed
        if (m_lastError.empty()) {
            m_lastError = "Could not establish SPP connection";
            if (m_onError) m_onError(m_lastError);
        }
        return false;

    } catch (const winrt::hresult_error &e) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_lastError = winrt::to_string(e.message());
        BT_ERR("Connection error: " + m_lastError);
        if (m_onError) m_onError(m_lastError);
        return false;
    } catch (...) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_lastError = "Connection failed with unknown error";
        BT_ERR(m_lastError);
        if (m_onError) m_onError(m_lastError);
        return false;
    }
}

void NativeBluetoothBackend::disconnect() {
    m_stopReconnect = true;
    m_reconnectCv.notify_all();
    // Don't join the reconnect thread here — it might be blocked in connect()
    // which can't be cancelled. Let it check m_stopReconnect and exit on its own.
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_reconnectAddress.clear();
    }

    // Let bytes sent just before (e.g. a "stop") leave while the link is up.
    if (m_connected.load())
        flushWrites(kFlushOnDisconnect);

    // Down before closing anything, so the failures the close causes in the
    // write and receive threads are not reported as a lost link.
    m_connected = false;
    stopReceiveLoop();
    clearWriteQueue();
    closeStreams();

    bool wasConnected = !m_deviceAddress.empty();
    m_deviceAddress.clear();

    if (wasConnected && m_onConnect)
        m_onConnect(false);
}

bool NativeBluetoothBackend::send(const std::string &data) {
    if (!m_connected.load()) {
        BT_LOG("Send dropped (not connected): " + data);
        return false;
    }
    // Never write here: the caller is usually the GUI thread, and a write on a
    // dead link waits for the whole WriteTimeout (see writeLoop).
    {
        std::lock_guard<std::mutex> lock(m_writeMutex);
        m_writeQueue += data;
    }
    m_writeCv.notify_all();
    return true;
}

// ── Write thread ───────────────────────────────────────────────
void NativeBluetoothBackend::writeLoop() {
    std::unique_lock<std::mutex> lock(m_writeMutex);
    for (;;) {
        m_writeCv.wait(lock, [this] { return m_writeStop || !m_writeQueue.empty(); });
        if (m_writeStop) break;
        std::string data;
        data.swap(m_writeQueue);
        m_writing = true;
        lock.unlock();
        writeNow(data);
        lock.lock();
        m_writing = false;
        m_writeCv.notify_all();   // flushWrites() waits for this
    }
}

void NativeBluetoothBackend::writeNow(const std::string &data) {
    DataWriter writer{nullptr};
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        writer = m_impl->writer;
    }
    if (!writer || !m_connected.load()) {
        BT_LOG("Send dropped (link closed): " + data);
        return;
    }

    try {
        BT_LOG("Sending " + std::to_string(data.size()) + " bytes: " + data);

        winrt::array_view<const uint8_t> view(
            reinterpret_cast<const uint8_t *>(data.data()), data.size());
        writer.WriteBytes(view);
        const uint32_t stored = writer.StoreAsync().get();

        // SerialDevice: the WriteTimeout ran out before every byte left.
        if (stored < data.size()) {
            handleLinkLost("Send timed out (" + std::to_string(stored) + " of "
                           + std::to_string(data.size()) + " bytes)");
            return;
        }
        BT_LOG("Send successful");
    } catch (const winrt::hresult_error &e) {
        handleLinkLost("Send failed: " + winrt::to_string(e.message())
                       + " (code " + hexCode(e.code()) + ")");
    } catch (...) {
        handleLinkLost("Send failed");
    }
}

void NativeBluetoothBackend::clearWriteQueue() {
    {
        std::lock_guard<std::mutex> lock(m_writeMutex);
        m_writeQueue.clear();
    }
    m_writeCv.notify_all();
}

void NativeBluetoothBackend::flushWrites(std::chrono::milliseconds maxWait) {
    std::unique_lock<std::mutex> lock(m_writeMutex);
    m_writeCv.wait_for(lock, maxWait, [this] {
        return m_writeStop || (m_writeQueue.empty() && !m_writing);
    });
}

// ── Link lost (robot switched off or out of range) ─────────────
void NativeBluetoothBackend::handleLinkLost(const std::string &reason) {
    // Report once, whichever thread (write or receive) notices first. A link
    // closed on purpose (disconnect, a new connect) is already marked down.
    bool expected = true;
    if (!m_connected.compare_exchange_strong(expected, false)) return;

    BT_ERR("Link lost: " + reason);
    m_receiving = false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_lastError = reason;
        if (m_loadOperation) {
            try { m_loadOperation.Cancel(); } catch (...) {}
            m_loadOperation = nullptr;
        }
    }
    clearWriteQueue();

    if (m_onConnect) m_onConnect(false);
    if (m_autoReconnect.load()) startReconnectThread();
}

bool NativeBluetoothBackend::isConnected() const {
    return m_connected.load();
}

std::string NativeBluetoothBackend::lastError() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_lastError;
}

void NativeBluetoothBackend::setAutoReconnect(bool enabled, int reconnectIntervalMs) {
    m_autoReconnect = enabled;
    m_reconnectInterval = reconnectIntervalMs;
    if (!enabled) {
        m_stopReconnect = true;
        m_reconnectCv.notify_all();
    }
}

void NativeBluetoothBackend::unpair(const std::string &address) {
    std::thread([this, address]() {
        try {
            auto devInfo = resolveDeviceByAddress(address);

            if (!devInfo || !devInfo.Pairing().IsPaired()) {
                if (m_onUnpairResult) m_onUnpairResult(true, {});
                return;
            }

            auto result = devInfo.Pairing().UnpairAsync().get();
            bool ok = (result.Status() == DeviceUnpairingResultStatus::Unpaired);
            if (m_onUnpairResult)
                m_onUnpairResult(ok, ok ? "" : "Unpair failed");
        } catch (const winrt::hresult_error &e) {
            if (m_onUnpairResult)
                m_onUnpairResult(false, winrt::to_string(e.message()));
        } catch (...) {
            if (m_onUnpairResult)
                m_onUnpairResult(false, "Unpair failed");
        }
    }).detach();
}

void NativeBluetoothBackend::receiveLoop() {
    BT_LOG("Receive loop started");

    // The streams of this link. closeStreams() swaps them out under the lock;
    // the copies keep the objects alive while a read is pending.
    DataReader reader{nullptr};
    bool isSerial = false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        reader = m_impl->reader;
        isSerial = static_cast<bool>(m_impl->serialDevice);
    }
    if (!reader) {
        BT_LOG("Reader is null, exiting receive loop");
        return;
    }

    while (m_receiving.load()) {
        try {
            auto loadOp = reader.LoadAsync(4096);

            // Store the operation so stopReceiveLoop() can cancel it.
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_loadOperation = loadOp;
            }

            auto bytesLoaded = loadOp.get();

            // Clear after successful completion.
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_loadOperation = nullptr;
            }

            if (bytesLoaded == 0) {
                // With SerialDevice this means ReadTimeout expired (no data).
                // With StreamSocket this means connection closed.
                if (isSerial) {
                    // SerialDevice timeout: just continue the loop.
                    // m_receiving will be checked on next iteration.
                    continue;
                }
                // StreamSocket: peer closed the connection
                if (m_receiving.load())
                    handleLinkLost("No bytes loaded (StreamSocket), connection closed");
                break;
            }

            std::vector<uint8_t> buffer(bytesLoaded);
            reader.ReadBytes(buffer);
            std::string str(reinterpret_cast<const char *>(buffer.data()), buffer.size());
            BT_LOG("Received " + std::to_string(bytesLoaded) + " bytes");
            if (m_onData) m_onData(str);

        } catch (winrt::hresult_canceled const &) {
            // Cancelled by stopReceiveLoop() or handleLinkLost() — exit immediately.
            BT_LOG("LoadAsync cancelled, exiting receive loop");
            break;
        } catch (winrt::hresult_error const &e) {
            auto code = e.code();

            if (!m_receiving.load()) {
                BT_LOG("Receive loop stopping");
                break;
            }

            // SerialDevice ReadTimeout throws HRESULT 0x80070102 (ERROR_WAIT_NO) or
            // similar. Treat as "no data available" and continue, unless the
            // error says the device is gone.
            if (isSerial && !isLinkGoneError(code)) {
                // Timeout or transient error on serial device — keep reading.
                // Only log at debug level to avoid spam.
                BT_LOG("SerialDevice timeout/error (code " + hexCode(code) + "), continuing");
                continue;
            }

            handleLinkLost("Receive error: " + winrt::to_string(e.message())
                           + " (code " + hexCode(code) + ")");
            break;
        } catch (...) {
            if (isSerial && m_receiving.load()) {
                // Transient error on serial device — keep trying
                continue;
            }
            BT_ERR("Unknown receive error");
            break;
        }
    }
    BT_LOG("Receive loop ended");
}

void NativeBluetoothBackend::stopReceiveLoop() {
    BT_LOG("Stopping receive loop...");
    m_receiving = false;

    // Cancel any pending LoadAsync operation.
    // IAsyncOperation::Cancel() is thread-safe and causes LoadAsync().get()
    // to throw hresult_canceled immediately, regardless of ReadTimeout.
    // For StreamSocket: also close the socket as a safety net.
    winrt::StreamSocket socket{nullptr};
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_loadOperation) {
            try { m_loadOperation.Cancel(); } catch (...) {}
            m_loadOperation = nullptr;
        }
        std::swap(socket, m_impl->socket);
    }
    try { if (socket) socket.Close(); } catch (...) {}

    if (m_receiveThread.joinable()) {
        BT_LOG("Waiting for receive thread to finish...");
        m_receiveThread.join();
        BT_LOG("Receive thread finished");
    }

    // Reader/writer cleanup is handled by closeStreams() in disconnect().
}

void NativeBluetoothBackend::startReceiveLoop() {
    m_receiving = true;
    m_receiveThread = std::thread(&NativeBluetoothBackend::receiveLoop, this);
}

// Reconnect loop: started when the link is lost, it tries the last address
// every m_reconnectInterval ms until a connect succeeds, and stays around
// (idle while connected) to catch the next drop. disconnect(), connect(),
// setAutoReconnect(false) and the destructor stop it.
void NativeBluetoothBackend::startReconnectThread() {
    std::string address;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        address = m_reconnectAddress;
    }
    if (!m_autoReconnect.load() || address.empty()) return;

    m_stopReconnect = false;
    bool expected = false;
    if (!m_reconnectRunning.compare_exchange_strong(expected, true))
        return;   // the running loop sees the drop on its next tick
    if (m_reconnectThread.joinable())
        m_reconnectThread.join();   // a finished loop: returns at once

    m_reconnectThread = std::thread([this]() {
        BT_LOG("Reconnect loop started");
        // The wait grows while the robot stays away and starts again from the
        // base step once it is back (zowi::nextReconnectDelayMs).
        int delay = m_reconnectInterval.load();
        while (!m_stopReconnect.load()) {
            {
                std::unique_lock<std::mutex> lock(m_reconnectCvMutex);
                m_reconnectCv.wait_for(lock,
                    std::chrono::milliseconds(delay),
                    [this] { return m_stopReconnect.load(); });
            }
            if (m_stopReconnect.load()) break;
            if (m_connected.load()) {
                delay = m_reconnectInterval.load();
                continue;
            }

            std::string target;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                target = m_reconnectAddress;
            }
            if (target.empty()) break;

            std::unique_lock<std::mutex> busy(m_connectMutex, std::try_to_lock);
            if (!busy.owns_lock()) continue;   // the caller is connecting
            if (m_stopReconnect.load()) break;
            BT_LOG("Reconnect attempt to " + target);
            if (connectLocked(target))
                delay = m_reconnectInterval.load();
            else
                delay = zowi::nextReconnectDelayMs(m_reconnectInterval.load(), delay);
        }
        BT_LOG("Reconnect loop ended");
        m_reconnectRunning = false;
    });
}

std::vector<std::string> NativeBluetoothBackend::listDiscoveredAddresses() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_discoveredAddrs;
}

std::vector<std::string> NativeBluetoothBackend::listDiscoveredNames() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_discoveredNames;
}

} // namespace zowi
