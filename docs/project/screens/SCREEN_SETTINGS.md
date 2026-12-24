# SCREEN_SETTINGS — SettingsScreen.qml

> App configuration hub. Shows the connection status and **situation-based
> contextual actions** (retry / forget / register / refresh / USB quick-connect)
> plus an option list: restore firmware, rename Zowi, search updates,
> calibrate, **change language**, **connect at start-up** (checkbox), theme,
> delete achievements, forget Zowi, **reset Zowi** (enabled only with a robot connected whose name is not `$`) and
> Help (the user guide in the app's language: `help_url` + `/<lang>/`), Quit (closes the app after asking).

- **File:** `src/views/screens/SettingsScreen.qml`
- **i18n context:** `"SettingsScreen.qml"`
- Pushed by `HomeScreen.settingsClicked`.

## Table of contents

- [Signals](#signals)
- [QML context used](#qml-context-used)
- [Commands sent](#commands-sent)
- [Implementation notes](#implementation-notes)

## Signals

| Signal | Emitted by | Consumed in |
|--------|-----------|-------------|
| `renameRequested()` | "Rename" option | `main.qml`: push→ WizardRename |
| `forgetCompleted()` | "Forget" flow finished | `main.qml`: replace→ Welcome |
| `calibrationRequested()` | "Calibrate" option | `main.qml`: push→ Calibration |
| `themeDialog` | "Theme" option | Dialog in `SettingsScreen.qml`: one row per theme (`Theme.themeIds()`) with five sample colors; choosing applies it (`Theme.applyTheme`), saves `theme` in `Session` and closes. See `COLORS_HOWTO.md` |
| `keyboard_global` option | "Control with the keyboard from any screen" row | Toggle row (☐/☑); the state lives in `main.qml` (`GlobalKeyControl`), saved in the session as `keyboardGlobalControl`, default `keyboard_global_control`. See `SCREEN_PAD.md` |
| `gamepad_global` option | "Control with a game controller from any screen" row | Toggle row (☐/☑), only listed when `Gamepad.supported` (SDL2 built in and `gamepad_enabled` on; `main.qml` sets `gamepadSupported`). The state lives in `main.qml` (a second `GlobalKeyControl`, `padControl`), saved in the session as `gamepadGlobalControl`, default `gamepad_global_control`. See `GAMEPAD_HOWTO.md` |
| `startup_connect` option | "Connect to the robot at start-up" row | Toggle row (☐/☑) bound to `Robot.startupConnect`, saved in the session; locked (with an explanation) when the system config file defines `startup_connect`. See `CONFIG_HOWTO.md` |
| `languageRequested()` | "Language" option | `main.qml`: replace the **whole stack** (`stack.replace(null, …)`) with Splash, where the language is picked; "Continue" then goes to Home again (registered Zowi, wizard flag and connection untouched) |

## QML context used

- `Robot`: `situation` (SituationConnected/Connecting/Disconnected/
  TransportLost/Unregistered/Demo), `activeTransport` (TransportUsb/
  TransportBluetooth), `connected`, `usbAvailable`, `appId`,
  `connectUsb()`, `connectToDevice(addr)`, `refreshTransports()`,
  `setTransportPreference(Robot.TransportAuto)`,
  `restoreFirmware(Config.get("factory_firmware_path"), batteryAcknowledged)`,
  `confirmRestoreBattery(bool)`; connections `onFirmwareRestoreStarted`,
  `onFirmwareRestoreProgress`, `onFirmwareRestoreFinished`,
  `onFirmwareRestoreBatteryLow`, `onSituationChanged`,
  `onConnectingChanged`.
- `Session`: `loadActiveZowiTransport()`, `loadActiveZowiName()`,
  `loadActiveZowiDeviceAddress()`, `saveWizardDismissed(false)`; connection
  `onSessionChanged`.
- `Config.get(...)`: `factory_firmware_path`, `help_url`,
  `message_duration`, theme colors.
- `ForgetController` + `MessageBar` (notifications).
- `AppVersion` and `UpdatePlatform`: installed version, update source and
  installation format.

## Commands sent

- None as raw strings. Firmware restore is driven by
  `Robot.restoreFirmware(path)` (STK500v1 flash of `factory_firmware_path`).
  Base firmware is detected via the app ID (`Robot.appId === "ZOWI_BASE_v2"`).

## Implementation notes

- **Situation model drives the actions**: Standby → connect + forget;
  Disconnected/TransportLost → retry +
  forget; Unregistered → register; Demo → refresh transports; plus a USB
  quick-connect whenever USB is present and not connected.
- Options are gated: `connGated` (restore/rename/calibrate need `Robot.connected`),
  `needsRegistration` (forget), and `enabledWhen` predicates (restore disabled on
  base firmware; calibrate enabled only on base firmware).
- Forget Zowi (the option and the "forget and set up again" action) first asks for confirmation
  in the same kind of modal (`forget_confirm`): the registration is removed from the app, the link
  is cut and, only if the registered Zowi is connected right now, it is left without a name (`R #`)
  first; see `TRANSPORT_HOWTO.md` → Forget. Over USB the message says it left the app
  (`forget_done`); over Bluetooth, whether the computer forgot it too. Cancel does nothing.
- Reset Zowi (always listed; enabled only while a robot is connected and its name is not `$`) asks for confirmation (`reset_confirm`) and sends `R $`: the robot returns to its factory state and is "born" again at its next start. Over USB, where no ack arrives, the timeout counts as done. When it is done the app disconnects from the robot (`userDisconnect()`), connects again 1.5 s later over the registered transport and, once connected, disconnects for good 1.5 s after (it waits in Standby until the user presses Connect). An information dialog (`reset_info`, a one-button `ConfirmOverlay`: empty `cancelText`) explains the next steps: the robot is about to be born (still, baby mouth: "Zowinin"); the next time the user connects the robot must be named. The status bar shows the robot emoticon (`activeZowiReset`) until the robot starts again or is renamed.
- Restore first asks for confirmation in an in-window modal (`ConfirmOverlay`, whole screen):
  "This will replace the robot's current firmware with the original BASE firmware. Do you want to
  continue?" (`restore_confirm`). When the battery is already known to be below the threshold the
  same dialog also warns about it (`restore_confirm_low_battery`), so the user confirms once and
  the restore is started with `Robot.restoreFirmware(path, true)` (battery acknowledged: no second
  question). If the level was not known yet, the restore still checks it and may ask the
  low-battery question afterwards. Cancel does nothing. Then it shows a live progress bar and a
  low-battery confirmation dialog
  (`onFirmwareRestoreBatteryLow` → `confirmRestoreBattery`). The dialog text quotes
  the real threshold (`Robot.lowBatteryThreshold`, config key
  `low_battery_threshold`, default 50 %).
- The "Language" row is text-only like the others, always enabled (`connGated: false`).
- **Search updates** is manual and informational. Windows checks the latest
  stable GitHub release; Linux checks EduTicTac's amd64 package index for the
  Ubuntu Jammy or Noble base (including LliureX 23/25). Only the application
  version is compared, not the Debian revision. Unsupported systems and
  network or data errors are reported. The dialog offers guidance for Debian
  packages, AppImage, Windows or a manual build; it never installs anything.
  AppImages on other Linux bases check GitHub instead.
  The direct HTTPS index check does not verify APT repository signatures.
- **Delete achievements** (key `achievements`) is hidden when the layer is off
  (`achievements_enabled`). Otherwise it opens a confirmation dialog
  (`delete_achievements_*` keys) and on "Delete" calls `Achievements.resetAll()`:
  achievements, usage counters and first visits go back to the initial state; rankings
  and the rest of the data are untouched.