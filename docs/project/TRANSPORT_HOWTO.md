# Transport Management (Bluetooth / USB) — How To

> Design document and test checklist for ZowiDesktop's transport abstraction layer.
> Covers Bluetooth SPP, USB serial, and the situation state machine that ties
> registration, connection, and transport selection together.

---

## Table of contents

- [1. Background & Design Decisions](#1-background--design-decisions)
- [2. Situation State Machine](#2-situation-state-machine)
- [3. State Resolution Logic](#3-state-resolution-logic)
- [4. Registration Flows](#4-registration-flows)
- [5. Rename & Firmware on Re-registration](#5-rename--firmware-on-re-registration)
- [6. Test Checklist (Casuistics)](#6-test-checklist-casuistics)
- [7. Persistence Keys (SessionStore)](#7-persistence-keys-sessionstore)
- [8. UI Integration](#8-ui-integration)
- [9. Build & Test](#9-build--test)
- [10. CLI Integration](#10-cli-integration)
- [11. Implementation Pointers](#11-implementation-pointers)
- [12. Adding a New Transport](#12-adding-a-new-transport)

---

## 1. Background & Design Decisions

ZowiDesktop originated from BQ's Android app (2015), which only supported
Bluetooth SPP. During desktop development, USB serial was added as an
alternative for machines without Bluetooth.

**Key design principles:**

1. **Transport is a user-visible choice when multiple transports are available** —
   the wizard asks the user to choose between Bluetooth and USB when both are
   available and no Zowi is registered yet. `Auto` is an internal default, not
   an option in the wizard.

   This was a real-world classroom requirement after deployment in the classroom
   with students: multiple Zowi units may be charging through several USB ports
   at the same time, while the teacher wants to connect a specific Zowi over
   Bluetooth. In that scenario, a fixed "Bluetooth wins" rule is not enough;
   the user needs to choose the connection path intentionally.

2. **Registration binds the transport** — `activeZowiTransport` (bt/usb) is
   persisted with the device address. Changing transport requires *forgetting*
   the Zowi; there is no live transport switch.

3. **Auto default (no registration)** — If both Bt and USB are present and no
   Zowi is registered, **Auto defaults to Bluetooth**. If the same robot appears
   on both, warn the user that USB is redundant and to unplug the cable if they
   want a single clean path.

4. **User choice overrides Auto** — If the user explicitly picks Bluetooth or
   USB while both are available, that selection wins for the current
   registration flow and must remain stable until the robot is forgotten.

5. **No pairing on USB** — USB registration is direct: detect the serial port,
   confirm connection, done.

6. **Forget Zowi** — clears the registration, always cuts the link and, over
   Bluetooth, attempts to unpair at the OS level. If the registered Zowi is the
   robot connected right now, it first leaves it without a name; it does not
   restore the firmware.

---

## 2. Situation State Machine

The situation is computed by the pure core function `zowi::computeSituation()` (`connection_rules.h`); `RobotController` calls it on every relevant event and exposes the result as the `situation` enum:

| Situation | Meaning |
|-----------|---------|
| `Demo` | No Bt/USB; headless/simulated mode |
| `Unregistered` | Transport(s) available, no Zowi registered |
| `Connecting` | Attempting to connect to registered device |
| `Connected` | Live link; robot operational |
| `Disconnected` | Registered but link down; auto-retry |
| `TransportLost` | Registered transport unavailable (e.g., Bt adapter gone) |
| `Standby` | Registered, transport available, and the app waits for the user to connect (`startup_connect` off); no retry, no timeout |

### State Diagram (simplified)

```
START
  │
  ├─ registered? ──no──► (btAvail || usbAvail)? ──no──► DEMO
  │                          │
  │                         yes
  │                          ▼
  │                 UNREGISTERED
  │                    (bt=pairing, usb=direct)
  │
  └─yes─► regTransport available? ──no──► TRANSPORT_LOST
       │
      yes
       ▼
   CONNECTING
     │
     ├─ connects? ──yes──► CONNECTED
     │
     └─no──► DISCONNECTED ──retry──► CONNECTING
```

### Contextual Actions by State

| State | Actions |
|-------|---------|
| `CONNECTED` | None (normal app actions) |
| `CONNECTING` | Cancel |
| `STANDBY` | Connect (status bar or Settings); Forget Zowi |
| `DISCONNECTED` | Retry; Forget Zowi; suggest other transport if available |
| `TRANSPORT_LOST` | Retry when transport returns; Forget & re-register on available transport; Demo |
| `UNREGISTERED` | Start registration; if both transports are available, ask the user to choose |
| `DEMO` | On Bt/USB appear → exit demo → start registration |

### Invariant Rules

- **Registered transport is fixed** — changing it requires *Forget Zowi*.
- **Auto defaults to Bluetooth** when both transports are present and there is no registration, but a user choice wins if explicitly selected.
- **Hotplug awareness** — any change in `btAvail`/`usbAvail`/`connected` re-evaluates state and updates UI without app restart.
- **No silent migration** — a transient link on the other transport (e.g. USB while registered to BT) never rewrites `activeZowiTransport`; a hotplug change while idle re-selects the backend so the connection returns to the registered transport.

---

## 3. State Resolution Logic

`RobotController` re-evaluates the situation (through `computeSituation()`) on these signals:

- `btAvail` / `usbAvail` — transport availability (hotplug)
- `registered` — `activeZowiDeviceAddress` exists
- `regTransport` — `activeZowiTransport` ("bt" | "usb")
- `connected` — live link to robot

**Resolution order:**

1. If no registration and both transports are available:
   - use the user-selected transport if one was explicitly chosen
   - otherwise use the `Auto` default (Bluetooth)
2. If not registered and only one transport exists → `Unregistered` on that transport
3. If registered & `regTransport` available → `Connecting`
4. If registered & `regTransport` NOT available → `TransportLost`
5. While `Connecting`:
   - Success → `Connected`
   - Fail → `Disconnected` (auto-retry)
6. If `Connected` drops → `Disconnected` (auto-retry)

---

## 4. Registration Flows

Starting the wizard clears populated `active*` session keys and disconnects any
existing link. Empty `active*` keys and other session settings are retained; OS
pairing is not removed.

When both Bluetooth and USB are available, the wizard asks the user which
connection to use, including when the internal preference is `Auto`. Once the
Zowi is saved, the selected transport is persisted as the robot's bound
registration transport.

### Bluetooth (pairing)

1. Scan → select device → pair (PIN 1234)
2. Connect → read name, `appId`, battery
3. Persist: `activeZowiDeviceAddress`, `activeZowiTransport="bt"`,
   `activeZowiName`, `activeZowiAppId`, `wizardDismissed=true`
4. If name = default → show `WizardRenameScreen`; otherwise keep the existing name

### USB (direct)

1. Enumerate serial ports → user selects / auto-detects
2. Connect → read name, `appId`, battery
3. Persist same keys, `activeZowiTransport="usb"`

### Explicit transport selection before registration

1. If both BT and USB are available, the wizard displays a choice prompt:
   - `Bluetooth`
   - `USB`
2. This choice is intentionally shown after real classroom use with students,
   where several Zowi can be charging at once through different USB ports while
   the teacher wants to register or connect a specific robot by Bluetooth.
3. The explicit choice is stored in the session or in the temporary selection
   state for the current registration flow, and then it becomes the persistent
   `activeZowiTransport` once registration completes.

---

## 5. Rename & Firmware on Re-registration

When a previously renamed / re-flashed robot is registered again:

- **Name** — if robot reports name ≠ `zowi_default_name` (case-insensitive),
  `WizardRenameScreen` is **skipped** and name is kept. A `MessageBar` shows:
  *"Robot already named 'X'. Keeping it."*
- **Name refresh** — whenever the connected robot reports its name (on every connection and identity poll), `main.qml` (`syncRobotName`) compares it with `activeZowiName` and saves the new one if another app or program changed it. Ignored for `#` / `$` (start-up names, see the rename flow), when another robot is plugged by USB (`usbMismatch`) and when nothing is registered.
- **Firmware (`appId`)** — read from `&&I <appId>%%`, persisted as
  `activeZowiAppId`. **Never restored** on re-registration.
- **Forget** (`ForgetController.qml`, TB21) — forgets only the Zowi saved in the
  session. (1) It sends `R #` (robot without a name) only when
  `zowi::shouldRenameOnForget()` says so: the situation is Connected, the link is
  up, there is no other robot on USB, the connected address or port is the
  registered one and the robot has said a name other than `#`. It never opens a
  link only to rename, and the identity polling is paused while it waits 3 s for
  the `&&F`. (2) It always calls `disconnectFromDevice()`, so no connect attempt
  or Bluetooth reconnect loop goes on with the forgotten robot and the core
  forgets its address or port. (3) Bluetooth: unpair at the OS level (8 s at
  most); USB: nothing to unpair, the message says only that it left the app.
  (4) The session is cleared. Forgetting completes even if the rename or the
  unpair fails. It does not restore the firmware.

---

## 6. Test Checklist (Casuistics)

> Format: `[ ]` = pending · `[x]` = verified

### A. Transport availability at start (no registration)

| ID | Scenario | Status |
|----|----------|--------|
| A1 | Only Bluetooth available | `[x]` |
| A2 | Only USB available | `[x]` |
| A3 | Both available, user selects Bluetooth | `[x]` |
| A4 | Both available, user selects USB | `[x]` |
| A5 | Neither available (Demo mode) | `[x]` |
| A6 | Cancel the connection choice: stay in the wizard without starting registration | `[ ]` |
| A7 | Return to the wizard after a choice and select the other connection | `[ ]` |
| A8 | A connection appears or disappears while the choice is open: check the resulting flow | `[ ]` |
| A9 | Both available, select USB and register a default-named Zowi: rename uses USB handling, including the no-ACK fallback | `[ ]` |

### B. Previous registration

| ID | Scenario | Status |
|----|----------|--------|
| B1 | Not registered + Bt available | `[x]` |
| B2 | Not registered + USB only | `[x]` |
| B3 | Registered by Bt (USB discarded) | `[x]` |
| B4 | Registered by USB (Bt discarded) | `[x]` |
| B5 | Registered transport unavailable | `[x]` |
| B6 | Complete registration by Bluetooth and USB in turn; restart and verify the saved transport and reconnection | `[ ]` |

### C. Connection result

| ID | Scenario | Status |
|----|----------|--------|
| C1 | Registered + connects | `[x]` |
| C2 | Registered + fails (offline/range/cable) | `[x]` |
| C3 | Not registered + connects during wizard | `[x]` |
| C4 | Not registered + fails during wizard | `[x]` |
| C5 | Hot loss of connection | `[x]` |
| C6 | Lose and restore the registered Bluetooth connection while USB is available: reconnect without changing registration | `[ ]` |
| C7 | Lose and restore the registered USB connection while Bluetooth is available: reconnect without changing registration | `[ ]` |

### D. Edge cases & conflicts

| ID | Scenario | Status |
|----|----------|--------|
| D1 | Same robot on Bt + USB simultaneously: respect the registered transport | `[x]` |
| D2 | Different robot on USB than the registered one (names differ): the link is dropped and not retried; a dialog on any screen asks whether to forget the registered Zowi and set up the one plugged in (nothing changes until the user confirms); the status bar shows "Other robot on USB" until it is unplugged. The CLI refuses with an error and sends nothing. Detection is by **name only** (USB has no unique id), so two robots with the same name are not told apart. The check runs only for a robot registered **before** this link and with a saved name: a robot being registered by the USB wizard, or a registration with no `activeZowiName`, is never compared (no default name is assumed) | `[x]` |
| D3 | Hotplug: show the appropriate disconnected or transport-unavailable state on loss, then connected after reconnection | `[ ]` |
| D4 | Demo with no registration → transport appears: offer registration, without implying a previous connection | `[ ]` |
| D5 | Registered to BT with USB also present: switching to USB is not possible without forgetting | `[ ]` |
| D6 | Registered to USB with Bluetooth also present: switching to Bluetooth is not possible without forgetting | `[ ]` |
| D7 | Multiple USB serial ports, including several Zowi: check detection and the device selected for registration | `[ ]` |
| D8 | A USB serial device that is not a Zowi is present: do not treat port availability as proof of a Zowi | `[ ]` |
| D9 | Demo after a registered connection times out: check recovery when the registered Zowi becomes reachable | `[ ]` |

### E. Re-registration of renamed / re-flashed robot

| ID | Scenario | Status |
|----|----------|--------|
| E1 | Default name → show rename screen | `[ ]` |
| E2 | Name ≠ default → skip rename, show notice | `[x]` |
| E3 | MessageBar shows existing name | `[x]` |
| E4 | `appId` parsed & persisted | `[x]` |
| E5 | `appId` shown in StatusBar + DevOverlay | `[x]` |

### F. Forget and register again

| ID | Scenario | Status |
|----|----------|--------|
| F1 | Forget a connected Zowi: leave it without a name (`R #`), cut the link, then clear registration | `[ ]` |
| F2 | Forget a disconnected or unreachable Zowi: no connection is opened to rename it, the reconnect attempts stop and the registration is cleared | `[ ]` |
| F3 | Unpairing fails: clear registration and report that OS unpairing failed | `[ ]` |
| F4 | After forgetting, `active*` session keys are removed, `wizardDismissed` is false and unrelated settings remain | `[ ]` |
| F5 | Forget and register again using the other connection: persist and reconnect using the new transport | `[ ]` |
| F6 | Cancel the forget confirmation: retain the registration and connection | `[ ]` |

---

## 7. Persistence Keys (SessionStore)

Both GUI and CLI share these keys (namespace `ZowiDesktop` / `ZowiApp`):

| Key | Type | Meaning |
|-----|------|---------|
| `activeZowiDeviceAddress` | string | Bt MAC or USB port identifier |
| `activeZowiName` | string | User-visible name |
| `activeZowiAppId` | string | Firmware identifier from `&&I` |
| `activeZowiTransport` | string | `"bt"` or `"usb"` (bound to registration) |
| `activeZowiBattery` | int | Last known battery % |
| `wizardDismissed` | bool | Skip welcome wizard |

**Config directory resolution** — platform default or explicit `configDir`:

- Linux: `$XDG_CONFIG_HOME` / `~/.config` + `/ZowiDesktop/ZowiApp.json`
- macOS: `~/Library/Application Support/ZowiDesktop/ZowiApp.json`
- Windows: `%APPDATA%\ZowiDesktop\ZowiApp.json`

---

## 8. UI Integration

- **SettingsScreen** — shows current `situation` + contextual actions
  (retry, forget, connect USB, register). The wizard presents the connection
  choice during registration when both Bluetooth and USB are available.
  Once the robot is registered, the form no longer exposes a live transport picker.
- **StatusBar** — Zowi face + name + state, and chips for battery (red below
  `low_battery_threshold`, 50 % by default), MAC, active transport (BT/USB) and
  firmware `appId`. See [STATUSBAR_HOWTO.md](STATUSBAR_HOWTO.md). A one-off notice
  also appears when the level drops below the threshold (`Robot.lowBatteryDetected`).
- **DevOverlay** — shows `Firmware (appId)` line.
- **WizardRenameScreen** — auto-skipped if robot name ≠ default.

---

## 9. Build & Test

```bash
# Build GUI (includes transport backends)
./build.sh --gui

# Run headless smoke test
QT_QPA_PLATFORM=offscreen ./build/src/gui/ZowiDesktop

# Core unit tests (includes transport constants)
ctest --test-dir build --output-on-failure
```

---

## 10. CLI Integration

The CLI (`zowi_cli`) uses the same `SessionStore` and transport backends.
Commands that flash firmware (`restore`, `alarm`, `adivinawi`) respect the
registered transport and `activeZowiDeviceAddress`.

```bash
zowi_cli status        # Shows situation, transport, battery
zowi_cli scan          # Bt scan
zowi_cli connect <MAC> # Bt connect
zowi_cli ports         # USB serial ports
zowi_cli restore       # Flashes over registered transport
```

Over USB, `control`, `calibrate`, `rename`, `shell` and the one-shot commands (`move`, `gesture`, `mouth`, `sing`) first compare the name the robot reports with the registered one; if a different robot answers they print an error with both names, send nothing and exit with code 1.

---

## 11. Implementation Pointers

| Component | File |
|-----------|------|
| Situation enum & state machine (`computeSituation`) | `src/core/include/zowi/connection_rules.h` / `.cpp` |
| Availability, selection, hotplug and recovery rules | `src/core/include/zowi/transport_manager.h` / `.cpp` |
| USB identification probe | `src/core/include/zowi/usb_probe.h` / `.cpp` |
| Link, identity and low-battery logic | `src/core/include/zowi/robot_link.h` / `.cpp` |
| ConnectionController (the orchestration, Qt-free; see [CONNECTION_CONTROLLER.md](CONNECTION_CONTROLLER.md)) | `src/core/include/zowi/connection_controller.h`, `src/core/src/connection_controller.cpp` |
| RobotController (Qt facade over `ConnectionController`) | `src/gui/controllers/RobotController.h` / `.cpp` |
| Bluetooth backend (Qt/BlueZ) | `src/backends/bt_qt/` |
| USB serial backend (POSIX) | `src/backends/bt_serial/` |
| USB serial backend (Win32) | `src/backends/bt_serial_win/` |
| Native Windows Bt (WinRT) | `src/backends/bt_native/` |
| Session persistence | `src/core/include/zowi/session_store.h` / `.cpp` |
| Settings UI | `src/views/screens/SettingsScreen.qml` |
| StatusBar | `src/views/components/StatusBar.qml` |

---

## 12. Adding a New Transport

To add a transport (e.g., Wi-Fi, BLE):

1. Implement `BluetoothApi` in `src/backends/<new>/`
2. Add to `src/backends/CMakeLists.txt` and GUI target link libraries
3. Extend the `RobotController::Transport` enum (`TransportWifi`, etc.) as the Qt-facing mirror
4. Teach `TransportManager` (`transport_manager.h`, core) to detect its availability and select it
5. Update `computeSituation()` (`connection_rules.h`) for the new transport priority
6. Add transport-specific UI strings to i18n files

---

*End of document*