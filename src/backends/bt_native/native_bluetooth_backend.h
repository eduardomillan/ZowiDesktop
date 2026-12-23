#pragma once

#include <zowi/bluetooth_api.h>
#include <winrt/Windows.Devices.Enumeration.h>
#include <winrt/Windows.Foundation.h>

#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <map>

namespace zowi {

class NativeBluetoothBackend : public BluetoothApi {
public:
    NativeBluetoothBackend();
    ~NativeBluetoothBackend() override;

    static bool hasAdapter();

    bool init() override;
    bool isAdapterAvailable() const override;
    void startDiscovery() override;
    void stopDiscovery() override;
    bool connect(const std::string &address) override;
    void disconnect() override;
    bool send(const std::string &data) override;
    bool isConnected() const override;
    std::string lastError() const override;
    void setAutoReconnect(bool enabled, int reconnectIntervalMs = 3000) override;
    void unpair(const std::string &address) override;

private:
    void receiveLoop();
    void stopReceiveLoop();
    void startReceiveLoop();
    void startReconnectThread();
    void closeStreams();

    // The real connection work; callers hold m_connectMutex.
    bool connectLocked(const std::string &address);
    // Writes run on their own thread so a dead link never blocks the caller
    // (the GUI thread): with the robot switched off, a SerialDevice write waits
    // for its whole WriteTimeout.
    void writeLoop();
    void writeNow(const std::string &data);
    void clearWriteQueue();
    void flushWrites(std::chrono::milliseconds maxWait);
    // A write or read failed on a live link: report it once and start the
    // reconnect loop. Safe from any thread.
    void handleLinkLost(const std::string &reason);

    winrt::Windows::Devices::Enumeration::DeviceInformation
    resolveDeviceByAddress(const std::string &address);
    bool ensurePaired(winrt::Windows::Devices::Enumeration::DeviceInformation &devInfo);
    bool connectSerialDevice(const std::string &address);
    bool connectStreamSocket(const std::string &address,
                             winrt::Windows::Devices::Enumeration::DeviceInformation devInfo);
    
    // DeviceWatcher event handlers
    void onDeviceAdded(winrt::Windows::Devices::Enumeration::DeviceWatcher const& sender,
                       winrt::Windows::Devices::Enumeration::DeviceInformation const& deviceInfo);
    void onDeviceUpdated(winrt::Windows::Devices::Enumeration::DeviceWatcher const& sender,
                         winrt::Windows::Devices::Enumeration::DeviceInformationUpdate const& deviceInfoUpdate);
    void onDeviceRemoved(winrt::Windows::Devices::Enumeration::DeviceWatcher const& sender,
                         winrt::Windows::Devices::Enumeration::DeviceInformationUpdate const& deviceInfoUpdate);
    void onEnumerationCompleted(winrt::Windows::Devices::Enumeration::DeviceWatcher const& sender,
                                winrt::Windows::Foundation::IInspectable const& e);

    mutable std::mutex m_mutex;
    std::string m_lastError;
    std::string m_deviceAddress;

    // One connection attempt at a time (caller or reconnect loop).
    std::mutex m_connectMutex;

    // Write queue, drained by m_writeThread (lives as long as the backend).
    std::mutex m_writeMutex;
    std::condition_variable m_writeCv;
    std::string m_writeQueue;
    bool m_writing = false;
    bool m_writeStop = false;
    std::thread m_writeThread;

    std::atomic<bool> m_connected{false};
    std::atomic<bool> m_discovering{false};
    std::atomic<bool> m_receiving{false};
    std::thread m_receiveThread;
    winrt::Windows::Foundation::IAsyncOperation<uint32_t> m_loadOperation{nullptr};

    std::vector<std::string> m_discoveredAddrs;
    std::vector<std::string> m_discoveredNames;
    
    // Almacenar dispositivos completos para emparejamiento
    std::map<std::string, winrt::Windows::Devices::Enumeration::DeviceInformation> m_discoveredDevices;
    
    // DeviceWatcher para descubrimiento en tiempo real
    winrt::Windows::Devices::Enumeration::DeviceWatcher m_watcher{nullptr};
    winrt::event_token m_addedToken;
    winrt::event_token m_updatedToken;
    winrt::event_token m_removedToken;
    winrt::event_token m_completedToken;

    std::atomic<bool> m_autoReconnect{true};
    std::atomic<int> m_reconnectInterval{3000};
    std::thread m_reconnectThread;
    std::atomic<bool> m_stopReconnect{false};
    std::atomic<bool> m_reconnectRunning{false};
    std::string m_reconnectAddress;            // guarded by m_mutex
    std::mutex m_reconnectCvMutex;
    std::condition_variable m_reconnectCv;

    struct Impl;
    std::unique_ptr<Impl> m_impl;

public:
    std::vector<std::string> listDiscoveredAddresses() const;
    std::vector<std::string> listDiscoveredNames() const;
};

} // namespace zowi
