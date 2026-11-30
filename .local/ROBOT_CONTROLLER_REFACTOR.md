# RobotController refactor — move its logic into core

> Status: **in progress — **done**: the 5 steps are implemented and committed, and the manual pass with a real robot over Bluetooth and USB passed. Problems found from now on are handled as GitHub issues.** Decision taken: split the logic of
> `RobotController` into several Qt-free classes in `src/core`, and keep **one**
> `Robot` object (a thin facade) for QML.

## Table of contents

- [Why](#why)
- [What `RobotController` does today](#what-robotcontroller-does-today)
- [Target design](#target-design)
- [Steps](#steps)
- [Tests](#tests)
- [Risks and how to cover them](#risks-and-how-to-cover-them)
- [Out of scope](#out-of-scope)
- [Outcome](#outcome)
- [Review of the other controllers](#review-of-the-other-controllers)

## Why

- `src/gui/controllers/RobotController.cpp` (~1,430 lines) holds most of the
  connection logic of the app, and it is Qt/C++ code outside `src/core`. The rule of
  the project is that the GUI is an adapter layer, not a second business-logic layer.
- That logic can only be exercised today with a real robot. In core it can be tested
  with a fake `BluetoothApi` and a virtual clock.
- A future web frontend (WebAssembly) needs the same logic. Rewriting it in
  TypeScript would duplicate it; moving it to core lets desktop, CLI and web share
  one copy.
- The other controllers are thin adapters over core modules and do not need this
  work. Two are special: `OnlineRankingClient` stays in the host on purpose (core has
  no network code), and `TimelineController` (422 lines) should be reviewed, but
  core already has `timeline_player`, so it is probably thin.

## What `RobotController` does today

Three responsibilities, mixed in one class:

1. **Link and robot state** — connect, disconnect, `sendData`, identity polling
   (`requestRobotData` + the poll timer), parsing what the robot sends
   (`parseIncoming`), and the name, appId and battery state, including the
   low-battery rule (`checkLowBattery`, one threshold: `low_battery_threshold`).
2. **Transports and situation** — detecting Bluetooth/USB availability
   (`pollTransports`, `refreshTransports`), USB port probing and the identity check
   (`startUsbProbe`, `probeNextUsbPort`, `usbProbeTick`, `finishUsbProbe`), transport
   preference and switching (`setTransportPreference`, `switchTransport`,
   `revertTransport`), the connect-attempt timeout (`onConnectTimeout`), the
   registration/transport binding (`persistRegistrationTransport`) and the
   situation state machine (`computeSituation`: Demo / Unregistered / Connecting /
   Connected / Disconnected / TransportLost).
3. **Firmware restore** — `restoreFirmware`, the battery confirmation
   (`confirmRestoreBattery`), the upload, the reconnection and the finish
   (`proceedWithRestore`, `continueAfterUpload`, `finishRestore`). Part of it is
   already encapsulated in `m_firmwareInstaller`.

## Target design

### In core (Qt-free, `src/core`)

Three classes, one file each, working names:

| Class | Owns |
|---|---|
| `RobotLink` (or `RobotSession`) | The `BluetoothApi` connection, connect/disconnect/send, identity polling cadence, message application (uses `MessageParser` and `RobotState`), name/appId/battery, low-battery rule and its "warn once" state |
| `TransportManager` | Availability of Bluetooth and USB, USB probing and identity check, transport preference and switching, connect timeout, registration/transport binding, and the situation state machine |
| `FirmwareRestore` | The restore sequence: battery check and confirmation, upload through the injected bootloader transport, reconnection, result |

Rules:

- **Timers and the clock are injected** through a small interface (schedule a
  callback after N ms, cancel it, read the time). The Qt side implements it with
  `QTimer`; tests use a virtual clock that they advance by hand.
- **Anything that talks to Qt or the operating system stays outside**: serial-port
  enumeration, Bluetooth adapter queries, temporary files, clipboard. They are
  reached through small injected interfaces.
- `computeSituation` becomes a **pure function** of its inputs (registered address,
  registered transport, availability, connected, connecting, timed out).
- Session persistence goes through `SessionStore` (already in core).
- No behaviour changes: the refactor must be invisible to the user.

### On the Qt side

- **One `Robot` object for QML**, as now. About 20 screens use `Robot.*`, and the
  three parts share state (connected, backend, situation). Splitting them into three
  QML objects would force touching every screen and keeping signals in sync between
  them, which is the easiest way to introduce regressions.
- `RobotController` becomes a **facade**: it keeps the same properties, signals and
  invokable methods, owns the Qt timers and the Qt backends, and delegates to the
  three core classes.
- The restore flow could later be exposed as its own object (`Firmware`), since only
  `SettingsScreen` uses it. Optional and later.

## Steps

Small steps; each one must build, pass `ctest` and leave the app working.

1. **[DONE] Pure pieces first** (`zowi/connection_rules.h`, `test_connection_rules`): the situation function, the
   low-battery rule and the connect timeout, with their core tests. The Qt
   controller calls them.
2. **[DONE] Link and identity** (`zowi/robot_link.h`, `zowi/scheduler.h`, `test_robot_link`): polling cadence, message application and the
   "warn once" low-battery state move to `RobotLink`.
3. **[DONE, see note] Transports and USB** (`zowi/transport_manager.h`, `zowi/usb_probe.h`, `test_transport_manager`, `test_usb_probe`). Note: `TransportManager` holds availability, preference and the selection/hotplug/recovery rules; `UsbProbe` is the probe sequencing. The blocking wait in `switchTransport` (pumps the Qt event loop) and `revertTransport` stay in the facade for now, and the Bluetooth adapter probe thread stays outside by design. Original text: availability tracking, USB probe sequencing, identity
   check, preference and switching move to `TransportManager`.
4. **[DONE] Firmware restore** (`zowi/firmware_restore.h`, `test_firmware_restore`): the sequence moved to `FirmwareRestore`, event-driven through the `Scheduler` (the old `processEvents` waits are timers now). The host supplies the actions through an `Env` of callbacks; the blocking STK500 upload and the qrc -> temp file copy stay in the facade. A second `restoreFirmware` while one runs is now ignored.
5. **[DONE]** Reduce `RobotController` to the facade and delete what became dead code: removed the blocking `switchTransport` / `revertTransport` and the writable `transport` property (nothing in QML used them), the `transport_timeout` config key they were the only readers of, and the unused `requestRobotData` wrapper. `RobotController.cpp` went from ~1,430 to ~1,070 lines; what remains needs Qt or the OS.

Estimate: several sessions in total.

## Tests

In `src/core/tests/`, linking only `Zowi::core` (core must stay Qt-free):

- A **fake `BluetoothApi`** that records what is sent and lets the test inject
  incoming data and connection changes (including frames split in two chunks, as
  seen on real Bluetooth links: `"&"` then `"&F%%"`).
- A **virtual clock**.
- Cases that today can only be checked with a robot: reconnect after a lost link,
  connect timeout falling back to Demo, USB identity mismatch, transport lost,
  switching and reverting transport, low battery warning once per drop, restore with
  low battery (confirm / cancel), restore failure paths.

## Risks and how to cover them

- **Regression in the connection logic.** It is the most delicate part of the app.
  Cover it with the tests above, keep each step small and compare behaviour before
  and after.
- **No hardware in automated tests.** Finish with a manual pass using a real robot,
  over Bluetooth and over USB: first-time wizard, rename, reconnect, forget/unregister,
  transport lost, low battery, and firmware restore.
- **Stale QML caches while testing the GUI.** Delete `~/.cache/ZowiDesktop` after a
  rebuild when the version number does not change.
- **A big uncommitted working tree makes a refactor hard to review.** Start from a
  clean commit.

## Out of scope

- The online ranking network client (the host owns the transport by design).
- Changing any behaviour, protocol or UI.
- Splitting the QML-facing `Robot` object into several context objects.

## Outcome

- The 5 steps are done: `connection_rules`, `RobotLink`, `TransportManager`, `UsbProbe`,
  `FirmwareRestore` and the injected `Scheduler` live in `src/core` with unit tests (fake
  backend + virtual clock). `RobotController` is a thin Qt facade (~1,070 lines, was ~1,430).
- The manual pass with a real robot (wizard, rename, reconnect, forget, transport lost,
  low battery, restore over Bluetooth and USB) passed. Any problem from now on goes through
  GitHub issues.
- What deliberately stays in the facade, and why, is in
  `docs/project/ARCHITECTURE.md` ("What stays in the facade").

## Review of the other controllers

The plan said `TimelineController` (422 lines) should be reviewed: core already has
`timeline_player`, so it was expected to be thin. **It is not thin.** About half of it is logic
that does not need Qt:

| What | Where today | Notes |
|------|-------------|-------|
| Name -> wire command resolution (movements, 13 gestures, 22 mouths) | `commandToString`, ~80 lines of `if (name == …)` | Hard-coded names and numeric ids; gesture ids "match GestureSelectorContent.qml exactly". The reverse-diagonal mouth is the magic number `17318416`, duplicated in `MouthSelectorContent.qml`. Untested. |
| Chip <-> command conversion (type, duration, direction strings) | `commandFromMap` and `loadSequence`, ~70 lines | String <-> enum tables; pure. |
| Duration -> ms (Slow 2000 / Medium 1000 / Fast 700), which movements take a direction | `getDurationMs`, `supportsFrontBackDirection`, `supportsLeftRightDirection` | Pure. |
| Expansion of repetitions into steps, with the chip index | `play()` | Pure. |
| "After an ack, what next" (movement vs. non-movement, display timer length, start / cycle timeouts) | `onRobotFinalAck`, `onMotionlessDisplayTimeout`, `sendNextCommand` | Decision logic around `TimelinePlayer`, untested. |

Only the `QTimer`s, `sendData` and the signals are Qt. Proposal: move the resolution, the
conversions, the duration/direction rules and the step expansion to `timeline_command`
(core), keep a small Qt glue, and add tests. Tracked as TM1 in `.local/TODO.md`. The other
controllers were not reviewed in depth: `ProjectsController`, `RankingController`,
`AchievementsController`, etc. wrap core stores as planned.

### TimelineController: done (TM1)

The logic listed above moved to core (`timeline_command`, `timeline_player`), with tests:
`timelineWireCommand` (name -> wire command, all movements, 13 gestures, 22 mouths, the
reverse-diagonal mouth via `kMouthReverseDiagonal`), the string <-> enum tables, `timelineDurationMs`,
the direction rules, `buildTimelineSteps` (expansion of repetitions, chip indexes, skipped chips)
and `TimelinePlayer::onFinalAck()` returning `TimelineNext` (what the host does after `&&F`).
`TimelineController` went from 422 to ~230 lines and keeps only the `QTimer`s, `sendData`, the
session persistence of the sequence and the signals. `TimelineController` no longer needs
`CommandsController`.

Two findings while moving it:

- **Fixed, not reachable from the UI:** the old code compared the movement name with
  `"Tiptoе Swing"` written with a **Cyrillic "е"** (U+0435), so it could never match; the
  Timeline selector does not offer Tiptoe Swing or Jump, so nobody noticed. Core uses the Latin
  `"Tiptoe Swing"`.
- **Behaviour kept on purpose, looks like a bug:** after the *last* step of a sequence that ends
  in a **movement**, the host does nothing (`TimelineNext::Nothing`): the final Stop and the
  `sequenceCompleted` signal (score / ranking) only happen when the sequence ends in an
  animation or a mouth, because only the display-timer path reaches the completion code. A
  test (`ack_last_movement_is_nothing`) records the current behaviour. To be checked with a
  real robot and, if confirmed, fixed in a separate change.
