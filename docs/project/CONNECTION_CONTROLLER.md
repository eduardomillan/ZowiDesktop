# Connection controller (`zowi::ConnectionController`)

> The robot connection of Zowi Desktop, Qt-free, in `src/core`. The GUI's
> `RobotController` is a thin Qt facade over it, and the Android app
> (ZowiAppReborn, NDK/JNI) uses the same code, so both apps behave alike.

## Table of contents

- [What it does](#what-it-does)
- [What stays in the host](#what-stays-in-the-host)
- [Interfaces the host provides](#interfaces-the-host-provides)
- [Threading](#threading)
- [Using it from a host](#using-it-from-a-host)
- [Firmware restore](#firmware-restore)
- [JNI notes](#jni-notes)
- [Tests](#tests)
- [Files](#files)

## What it does

`ConnectionController` is the orchestration that used to live in
`src/gui/controllers/RobotController.cpp`, moved unchanged in order and rules. It
ties together the core pieces that already existed:

| Piece | Role |
|-------|------|
| `RobotLink` | Identity polling, parsing, name / appId / battery, low battery once, USB identity check |
| `TransportManager` | Availability, transport selection, hotplug, recovery after a connect timeout |
| `UsbProbe` | Non-blocking USB identification of the robot |
| `FirmwareRestore` + `FirmwareInstaller` | Restore / install sequence and the STK500 upload |
| `connection_rules.h` | Situation, connect timeout, startup-connect resolution |

On top of them it owns the connection state (connected, connecting, scanning,
device address, USB mismatch, restoring), the backend callbacks, the connect
watchdog, the periodic availability check (every 2.5 s), the post-timeout
recovery, the registration in the session (address, transport, appId) and the
situation, which it recomputes and reports on every relevant event.

## What stays in the host

The desktop host (`RobotController`) keeps only what needs Qt or the OS:

- the `Q_PROPERTY`s, signals and `Q_INVOKABLE`s that QML binds to, and the
  translated texts (`tr()`), built from the core's error and result codes;
- the `QtScheduler` (QTimer) behind the `Scheduler` interface;
- the platform services: concrete backends (`NativeBluetoothBackend` /
  `QtBluetoothBackend`, the serial backend with its baud rate, boot delay and
  DTR), the Bluetooth-adapter probe on a background thread, and the queued
  delivery of backend callbacks to the GUI thread;
- the copy of a `qrc:` firmware to a temporary file and its removal;
- the clipboard (`copyText`).

## Interfaces the host provides

All in `zowi/connection_controller.h`:

| Interface | What the host implements |
|-----------|--------------------------|
| `Scheduler` | Monotonic clock and one-shot timers (existing interface) |
| `ConnectionPlatform` | `post()` (run a task later on the scheduler's thread), the three backend factories (Bluetooth, serial control, USB probe), `hasSerial()`, `listSerialPorts()`, `bluetoothAdapterAvailable()` (last known answer; may start a background check), the serial actions of the firmware upload (bootloader baud, running baud, reset pulse) and `pumpEvents()` during the blocking upload |
| `RegistrationStore` | `get(key, fallback)` / `set(key, value)` for the session keys of the registered Zowi (`activeZowiDeviceAddress`, `activeZowiName`, `activeZowiTransport`, `activeZowiAppId`, `transport`, `startupConnect`), and `writable()`. `SessionRegistrationStore` is a ready implementation over the session file (`SessionStore`, with an optional `configDir`) |
| `ConnectionListener` | Optional: one virtual method per event (connection, scan, device, appId, battery, low battery, data, acks, errors, USB mismatch, unpair, transports, situation, startup connect, restore phases) and `onLog(level, text)` |

`ConnectionConfig` carries the settings (`usb_baud`, `usb_bootloader_baud`,
`connect_timeout`, `low_battery_threshold`, `restore_simulate_low_battery`, the
poll interval and the USB probe timeout); `ConnectionConfig::fromConfig()`
reads them from a `ConfigStore`.

## Threading

The controller has no threads. Every call and every callback runs on the thread
of the injected `Scheduler`. Backends may report from other threads: the
controller hands each callback to `ConnectionPlatform::post()`, which must run
it later on the scheduler's thread. The desktop uses a queued Qt call (as it
did before the move, even from the GUI thread); Android can use a `Handler`.
A queued callback that arrives after the controller is destroyed does nothing.

## Using it from a host

```cpp
ConnectionController cc(scheduler, platform, store, ConnectionConfig::fromConfig(config));
cc.setListener(&listener);
cc.start();                                   // Bluetooth backend, poll, first snapshot
cc.finishStartup(firstBluetoothAnswer);       // after the host's first adapter check
cc.configureStartup(definedBySystem, value);  // startup_connect (Standby when off)

cc.connectToDevice("B4:9D:0B:32:41:0E");     // Bluetooth
cc.connectUsb();                              // USB: known port, or identify one
cc.sendData("&&I%%");
ConnectionState s = cc.state();               // or cc.stateJson()
```

## Firmware restore

1. `checkRestore(path)` says whether a restore can start (`Ok`, `AlreadyRunning`,
   `EmptyPath`, `NotConnected`, `NoTarget`).
2. The host prepares a local `.hex` file (the desktop copies a `qrc:` resource);
   on failure it calls `failRestore(code, detail)`.
3. `startRestore(localPath, batteryAcknowledged)` runs the sequence; progress,
   the low-battery question (`confirmRestoreBattery()`) and the result come
   through the listener. While the installer owns the line, the identity poll
   sends nothing and the robot's bytes go to the installer.

## JNI notes

- No templates of our own on the boundary; abstract interfaces for the platform,
  the store and the listener (one C++ adapter class each on the JNI side).
- No exceptions escape: configuration parsing catches its own errors, and
  `stateJson()` replaces bytes that are not UTF-8 (the robot's name and appId come
  from the wire) with U+FFFD instead of throwing. The JNI bridge does not need its
  own `try` / `{}` fallback for that case.
- Strings are `std::string` (the bytes on the wire); state is the plain
  `ConnectionState` struct or `stateJson()`.
- Standard containers appear where they are natural (`std::vector<std::string>`
  for the serial ports, `std::unique_ptr` for the backends the platform builds).

## Tests

`src/core/tests/test_connection_controller.cpp`, with a fake platform (queued
`post()`), fake backends and a virtual clock: connection and disconnection, the
connect timeout falling back to Demo, the silent Bluetooth retry after it, USB
hotplug (plug, unplug while connected, replug and reconnect), the USB identity
check and mismatch (and no check while the USB wizard registers the robot or when no name is saved), low battery reported once, the pause during the firmware
restore, the restore checks and early failure, Standby with `userDisconnect`,
`stateJson()`, and a queued callback arriving after the controller is gone.

## Files

| File | Content |
|------|---------|
| `src/core/include/zowi/connection_controller.h`, `src/core/src/connection_controller.cpp` | The controller and its interfaces |
| `src/core/tests/test_connection_controller.cpp` | Its tests |
| `src/gui/controllers/RobotController.h` / `.cpp` | The Qt facade (platform, session access, signals, qrc copy) |
