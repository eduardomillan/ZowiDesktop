# Development Plan — Zowi Desktop

> This is a living document. Edit it to reflect the actual roadmap and priorities.

## Table of contents

- [Release Plan](#release-plan)
- [Architecture](#architecture)
- [Milestones](#milestones)
  - [M1 — Initial release ✅](#m1--initial-release-)
  - [M2 — Debian packaging + Wayland ✅](#m2--debian-packaging--wayland-)
  - [M3 — Automated releases + multi-distro ✅](#m3--automated-releases--multi-distro-)
  - [M4 — USB support ✅](#m4--usb-support-)
  - [M5 — Firmware restore GUI + transport selection ✅](#m5--firmware-restore-gui--transport-selection-)
  - [M6 — Transport intelligence + gamepad ✅](#m6--transport-intelligence--gamepad-)
  - [M7 — Calibration and mouth/gestures in gamepad + editor ✅](#m7--calibration-and-mouthgestures-in-gamepad--editor-)
  - [M8 — Basic projects ✅](#m8--basic-projects-)
  - [M9 — Advanced projects ✅](#m9--advanced-projects-)
  - [M10 — Games ✅](#m10--games-)
  - [M11 — Ranking ✅](#m11--ranking-)
  - [M12 — Achievements ✅](#m12--achievements-)
  - [M13 — Connection control ✅](#m13--connection-control-)
  - [M14 — Languages, CLI and controller 🚧](#m14--languages-cli-and-controller-)
  - [Postponed features](#postponed-features)
  - [Future milestones 🕒](#future-milestones-)
  - [Application new features 🕒](#application-new-features-)
- [Testing](#testing)
- [Technical notes](#technical-notes)
- [Repository strategy (monorepo vs. multiple repos)](#repository-strategy-monorepo-vs-multiple-repos)

## Release Plan

Status:

- ✅ Done
- 🚧 Under development
- 🕒 Planned

| Version | Milestone | Description | Status |
| --- | --- | --- | --- |
| **0.1.0** | M1 | Initial release: desktop GUI and CLI, Bluetooth connection, behaviours, firmware, i18n (all locales) | ✅ |
| **0.2.0** | M2 | Debian/Lliurex packaging + Wayland support | ✅ |
| **0.3.0** | M3 | Automated GitHub Releases, signed APT repo, translations embedded in binary | ✅ |
| **0.3.2** | M3 | Multi-distro .deb (jammy + noble), AppImage on older base | ✅ |
| **0.4.0** | M4 | USB firmware flashing,`ports` subcommand, CLI tests by transport, splash no-BT banner | ✅ |
| **0.5.0** | M5 | Firmware restore GUI (BT+USB), low-battery confirmation,`adivinawi` CLI, transport selection in GUI | ✅ |
| **0.6.0** | M6 | Transport situation state machine, automatic transport, persistent preference, DEV overlay, restore feedback | ✅ |
| **0.7.0** | M7 | Zowi calibration (servo trims via`C`/`G` protocol commands) | ✅ |
| **0.8.0** | M8 | Basic projects | ✅ |
| **0.9.0** | M9 | Advanced projects | ✅ |
| **0.10.0** | M10–M11 | Games; ranking (local global ranking, optional world ranking), per-installation configuration | ✅ |
| **0.11.0** | M12 | Achievements layer (collection, unlock rules, locked content, on/off switches), renaming improvements | ✅ |
| **0.11.1** | M12 | Manual update check in Settings | ✅ |
| **0.11.2** | M12 | Timeline sequences ending with a movement count, shorter window titles | ✅ |
| **0.11.3** | M12 | Calibration from zero trims with explanatory texts and a CALIBRATED celebration, player and score in the status bar, USB robot mismatch notice, `calibrated` achievement | ✅ |
| **0.12.0** | M12 | Ten new achievements with configurable thresholds, nine more start-screen animations with a ready flash, all colors configurable and six color themes (`Theme` module) | ✅ |
| **0.13.0** | M13 | The app no longer connects by itself at start-up (`startup_connect`, `Standby` situation), Connect/Disconnect button in the status bar, robot name on the start screen, `help_url` | ✅ |
| **0.13.1** | M13 | The Zowi face in the status bar is the connect button (with confirmation to disconnect), `zowi_cli` switches (`projects unblock`, `quiz-wait`, `achievements layer/locking`) that a running app notices, emoticons on buttons, configurable fading and bigger confirmation dialogs | ✅ |
| **0.13.2** | M13 | "Quit" option in Settings; fixes the Windows build of 0.13.1 | ✅ |
| **0.13.3** | M13 | CLI diagnostics (`config sources`, `logs`, `doctor`, extended `status`, `version --check`, `support-bundle`, `connect --scan`), command history in `zowi_cli shell`, update rules shared by app and CLI, the connection orchestration moved to core (shared with Android), personal data summary in the README | ✅ |
| **0.13.4** | M13 | `zowi_cli achievements lock`, closing the window asks first, `zowi_cli` from the AppImage, Nano flashing helper for developers, installed `zowi_cli` works from any folder, gentler flapping, messages stay longer, clearer first-connection messages | ✅ |
| **0.14.1** | M14 | German, Italian, Portuguese and Russian; drive Zowi with a real game controller (USB or Bluetooth, SDL2) on the Gamepad screen and, with its own Settings option, from any screen; Ctrl+Alt+click on the configuration chips lists the keys of each file; the administration shortcuts say when they are off; random player numbers | ✅ |
| **0.14.0** | M14 | One window at a time (`single_instance`), administration shortcuts with ten quick clicks on the MAC chip (checkboxes), firmware install notice when it stops midway, calibration, Timeline and Draw-the-mouths stop when the robot disconnects, low battery warning at 20 % with the time it got low | 🚧 |


## Architecture

```
src/
├── core/          # Qt-free C++20 static library (zowi::core)
│   ├── session_store       # Persistent key-value store (JSON)
│   ├── config_store        # Read-only config loader
│   ├── translation_engine  # JSON-based i18n (all locales)
│   ├── robot_commands      # Firmware command builder (20 movements)
│   ├── robot_state         # Cached robot identity/battery state
│   ├── message_parser      # Parses incoming robot stream messages
│   ├── movement_sequencer  # Drives sequences of timed movements
│   ├── calibration_session # Servo trim calibration state machine
│   ├── projects            # Discover lessons data (project_model, projects_store, projects_preferences_store)
│   ├── bluetooth_api       # Abstract backend interface
│   ├── protocol            # Firmware framing (&&cmd value%%)
│   ├── device_info         # Device struct (name, address, rssi)
│   └── transport_constants # usb/bt transport identifiers
├── backends/
│   ├── bt_qt/       # Bluetooth SPP via Qt + BlueZ D-Bus (POSIX)
│   ├── bt_native/   # WinRT Bluetooth backend (Windows only)
│   ├── bt_serial/   # USB/serial TTY backend (POSIX)
│   └── bt_serial_win/ # Win32 USB/serial backend (Windows only)
├── firmware/      # STK500v1 protocol + bundled .hex files
├── cli/           # CLI consumer (zowi_cli) — 19 subcommands
├── gui/           # Qt/QML GUI consumer — 7 controllers
└── views/         # QML screens (14) + template + components (7)
```

- `zowi::core` is 100 % Qt-free: it has no Qt dependency at all, and its only
  third-party dependency is `nlohmann/json`. Platform-dependent plumbing (the
  translation file loader, the `SessionStore` config directory, log sinks) is
  injected by the consumers — see [ANDROID_VERSION.md](ANDROID_VERSION.md).
- GUI and CLI share `core` and `backends` but are independent consumers.
- Four backends implement `BluetoothApi`: `bt_qt` (BlueZ D-Bus SPP, POSIX),
  `bt_native` (WinRT, Windows), `bt_serial` (POSIX termios) and
  `bt_serial_win` (Win32 serial).

## Milestones

### M1 — Initial release ✅

- [x] Desktop GUI and CLI to connect to Zowi over Bluetooth

- [x] Multilingual support (all locales)

- [x] Persistent session and device configuration

- [x] Device discovery and pairing flow

- [x] Connection status and battery indicators

- [x] Basic firmware management (restore, alarm)

- [x] Windows and Linux builds (AppImage + portable)

### M2 — Debian packaging + Wayland ✅

- [x] Official Debian/Lliurex package (`zowi-desktop`)

- [x] Signed APT repository for easy install and updates

- [x] Wayland session support

- [x] GPG-signed repository metadata

### M3 — Automated releases + multi-distro ✅

- [x] Automated release pipeline (tag → AppImage + `.deb`)

- [x] Embedded translations in application binary

- [x] Multi-distro support (Ubuntu 22.04 / 24.04)

- [x] Forward-compatible AppImage on older base

### M4 — USB support ✅

- [x] USB/serial connection as alternative to Bluetooth

- [x] USB port enumeration and auto-detection

- [x] Firmware flashing over USB

- [x] Organised test suite by transport type

- [x] Splash screen guidance when no Bluetooth available

### M5 — Firmware restore GUI + transport selection ✅

- [x] Restore firmware from GUI (Bluetooth + USB)

- [x] Battery safety check before restore

- [x] Game firmware install (Adivinawi)

- [x] User-selectable transport in Settings

- [x] Visual feedback during restore (progress bar + status)

### M6 — Transport intelligence + gamepad ✅

- [x] Automatic transport detection and switching

- [x] USB hotplug awareness

- [x] Persistent transport tied to device registration

- [x] Developer diagnostics overlay

- [x] Gamepad control screen (PadScreen) with directional pad and action buttons

- [x] Real-time command sending and speed control validation

- [x] Compile the bt library for Windows

- [x] Test the Windows version and fix bugs

### M7 — Calibration and mouth/gestures in gamepad + editor ✅

- [x] Zowi calibration (servo trims)

- [x] Gamepad mouth control

- [x] Gamepad gestures control

- [x] Custom mouth editor (draw/edit arbitrary LED-matrix patterns)

### M8 — Basic projects ✅

- [x] Move objects

- [x] The shape of a robot

- [x] Zowi eyes and ultrasounds

- [x] The Zowi legs and servos

- [x] The gravity and calibration

- [x] Add all the available mouth and gestures to Gamepad

### M9 — Advanced projects ✅

- [x] Robot choreography

- [x] The alarm robot

- [x] Fortune-telling robot

- [x] Bitbloq I: Hello World

- [x] Bitbloq II: Sensors

- [x] New project "Mouth"

- [x] Arrange the projects logically

- [x] Add a sounds screen (like mouths screen)

### M10 — Games ✅

- [x] Game: Memory — Local ranking implemented (see `RANKING_HOWTO.md`)

- [x] Game: Draw the mouth — Local ranking implemented (see `RANKING_HOWTO.md`)

- [x] Game: Timeline — Persistence is deferred to a future phase

### M11 — Ranking ✅

- [x] Single local global ranking (Memory, Draw the mouth, Timeline; players `Player-NNN`) — see `RANKING_HOWTO.md`

- [x] Optional world ranking: read-only tab, sharing, delete, taken-number flow, Cloudflare Worker deployed

- [x] Layered per-installation configuration (system file > environment > user file > defaults), see `CONFIG_HOWTO.md`

- [x] End-to-end manual test of the world ranking (see `RANKING_HOWTO.md`)

- [x] Access to the ranking from the home screen

- [x] Low battery management — status bar marker, one-off warning, single configurable threshold (`low_battery_threshold`); the robot-side alarm at 20 % belongs to the new firmware

### M12 — Achievements ✅

- [x] Achievements layer — 28 achievements, unlock rules, collection screen, unlock notice, locked gamepad movements and Mouths Editor, Settings reset, `zowi_cli achievements`, and the `achievements_*` config switches that turn the layer (or only its locking) on or off; see `ACHIEVEMENTS_HOWTO.md`

- [x] Enhance renaming, max. length, chars allowed — letters only, at most 10 bytes (firmware buffer), validated in core, CLI and the pairing screen

- [x] Allow renaming with startup names $ and #

- [x] Refactor: `RobotController` and `TimelineController` logic moved to Qt-free core, validated with a real robot

- [x] Wizard transport choice when both Bluetooth and USB are detected — the user can choose which connection path to use

- [x] Review transport and connection scenarios; see [test checklist](TRANSPORT_HOWTO.md#6-test-checklist-casuistics)

- [x] Configure an APT repository

- [x] New achievements — `hello`, `new_name`, `both_ways`, `new_brain`, `top_student`, `mouth_artist`, `dj`, `choreographer`, `memory_elephant`, `podium`; see [ACHIEVEMENTS_HOWTO.md](ACHIEVEMENTS_HOWTO.md#how-each-achievement-is-earned)

- [x] Show the current player and score in the status bar, switchable with `status_bar_show_player` (default `true`)

- [x] Calibration review — starts from zero trims, child-friendly texts in every step, Back goes one step back, CALIBRATED celebration screen (`calibrated_close_delay`), `calibrated` achievement; see [SCREEN_CALIBRATION.md](screens/SCREEN_CALIBRATION.md) and [SCREEN_CALIBRATED.md](screens/SCREEN_CALIBRATED.md)

- [x] Different robot on USB than the registered one (TB13) — dialog on any screen, "Other robot on USB" in the status bar, the CLI refuses; see [TRANSPORT_HOWTO.md](TRANSPORT_HOWTO.md)

- [x] Achievement thresholds configurable in `config.json` (`achievements_*`), and the original vs added achievements documented in [ACHIEVEMENTS_HOWTO.md](ACHIEVEMENTS_HOWTO.md)

- [x] Color themes (TN14) — Classic, Dark, High contrast, Orange, Blue and Brown, chosen in Settings and kept between runs; see [COLORS_HOWTO.md](COLORS_HOWTO.md#color-themes)
- [x] All colors configurable (TM3) — the 48 `color_*` keys of `config.json`, read through the `Theme` module, with a check that keeps literal colors out of the QML; see [COLORS_HOWTO.md](COLORS_HOWTO.md)

- [x] Start screen: 15 logo animations and a flash when the cool-down ends; see [ANIMATIONS.md](ANIMATIONS.md#splash-logo-animation)


### M13 — Connection control ✅

- [x] Manual start-up connection — by default the app waits in the new `Standby` situation instead of connecting after the start screen, showing the registered Zowi (or "Not registered") in the status bar; `startup_connect` in `config.json`, a Settings option, and a system-file lock; see [ARCHITECTURE.md](ARCHITECTURE.md) and [CONFIG_HOWTO.md](CONFIG_HOWTO.md)

- [x] The Zowi face in the status bar is the connect button: it connects or reconnects the robot and, after asking, disconnects it (the old Connect / Disconnect button was removed)

- [x] Start screen shows the registered robot's name instead of "ZOWI"

- [x] Settings: Calibrate right after Rename; the `hospital_url` key is now `help_url`

- [x] Robot names on forgetting and resetting — forgetting a connected Zowi leaves it without a name (`R #`) instead of renaming it to the default; the rename screen shows `Zowi` in the field for a robot named `#` or `$`, with a notice saying that it has no name or is in factory state; new Settings option "Reset Zowi" (enabled only with a robot connected that is not already `$`, asks first) sends `R $` to return it to factory state

- [x] Status bar shows "Zowinin" for a robot named `$` and "Unknown" for `#`; a registered robot left as `#` is named `Zowi` after 4 s and the rename screen opens

- [x] Projects unlock one after another (the quiz of the previous one in `projects/index.json` must be passed; `projects_progressive_unlock`, follows the achievements lock) and every locked button or tile shows a padlock

- [x] Keyboard control of the robot in the Gamepad screen, with the same keys as the CLI `control` command; the key map is shared (`src/core`), which also fixes the Windows CLI missing the action letters

- [x] Keyboard control from any screen — Settings option (`keyboard_global_control`) that makes the Gamepad keys work on Home, Settings, Sounds, Mouths and Gestures too; each key shows an orange-on-white notice and its button big in the middle of the window (`keyboard_effect_size`, `keyboard_effect_opacity`); ⌨️ icon in the status bar while it is on (it was 🎮 until TN26 gave that one to the game controller); `Z` for jitter

- [x] Administrator switches for the quizzes and achievements — `zowi_cli projects unblock [id|all]`, `zowi_cli projects quiz-wait`, `zowi_cli achievements layer|locking` (saved in the session; priority system > environment > user > session > compiled) and the run-time shortcut `Ctrl+Shift+Q` for the quiz waiting time (`projects_quiz_wait`)

- [x] Status bar icon for "Connect at start-up" (🔌), shown only while the option is on

- [x] Complete CLI with diagnostic commands — `config sources`, `logs` (and the CLI's own daily log), `doctor` (`--json`, `--network`), extended `status`, `version --check`, `support-bundle`, plus `connect --scan`; done and tested on Linux, **pending a test on Windows**. Plan in `.local/CLI_DIAGNOSTICS.md` (TN17); usage in [ZOWI_CLI_HOWTO.md](ZOWI_CLI_HOWTO.md)

- [x] Improve the CLI shell with history — up/down recall in the interactive `zowi_cli shell` (Linux; Windows planned), tested with a real robot


### M14 — Languages, CLI and controller 🚧

Planned:

- [x] Four more languages — German, Italian, Portuguese (European, `pt_PT`) and Russian, with their flags on the start screen, as in ZowiAppReborn (TN23); the machine translations are accepted as they are: corrections from native speakers come as issues

- [ ] Test the M13 CLI diagnostics on Windows: `config sources`, `logs` and `doctor` (TN17; the Windows probes of `doctor` are not compiled yet)

- [x] Game controller support in the Gamepad screen: drive the robot with a real gamepad (USB or Bluetooth), same actions and rules as the on-screen buttons, read with SDL2 (TN26; see [GAMEPAD_HOWTO.md](GAMEPAD_HOWTO.md)); tried with a real controller over USB and Bluetooth on Linux, not on Windows yet

- [x] Settings option for the controller ("Control with a game controller from any screen", `gamepad_global_control`), separate from the keyboard one, so the controller drives the robot from other screens too (TN26); a 🎮 chip in the status bar while a controller is plugged in

- [x] Ctrl+Alt+click on the 🖥️ / 👤 status bar chips lists the keys of the system or user configuration file, with their values and whether each one is in effect (TN27; for administrators)

Done in this milestone so far:

- [x] Only one window at a time, with the `single_instance` key (TN24)

- [x] Ten quick clicks on the MAC in the status bar open the administration shortcuts, only when `achievements_allow_shortcuts` is on (TN22)

- [x] The administration locks show, discreetly, in the status bar detail panel, and the shortcuts say when they are off; each one tells whether the system file or the factory value decides it (TN25)

- [x] Calibration, Timeline, Draw the mouths and firmware installs react when the robot disconnects, and a failed install says what to do (TB16, TB17); accepted without a robot test, incidents go to issues (see `AGENTS.md`)


### Postponed features

Taken out of the milestones until something they depend on is ready; each one says what it waits for.

Until the Android port settles the `ConnectionController` API:

- [ ] CLI connection on the shared core pieces — flashing through `FirmwareRestore`, identity through `RobotLink`, optionally the shell on `ConnectionController` (TN19; see [CONNECTION_CONTROLLER.md](CONNECTION_CONTROLLER.md)). The CLI works as it is, the change brings nothing new for users, and every step needs a test with a real robot over Bluetooth and USB

Until a new firmware build (`ZOWI_DESKTOP_FW`):

- [ ] Alarm threshold at 20 % in the new firmware (TN8)

- [ ] Command that returns the four stored trims, so the calibration starts from the real values (TM2)

- [ ] One firmware source for Zowi and Otto, with one image per robot (TN21)

Until the use of the app grows and it is worth the effort:

- [ ] Configuration screen inside the app, writing the user and system configuration files (TN12)


### Future milestones 🕒

- [ ] Projects in CLI. List, show, reset, prefs, etc.

- [ ] Review the privacy policy (`PRIVACY.md`, draft) with the Generalitat's data protection office

- [ ] Design improvements

- [ ] Games in CLI

- [ ] Create and save new mouths, gestures and sounds

- [ ] Export and import mouths, gestures and sounds as files, to share them without a server (complements the item above)

- [ ] Data packs: load projects, quizzes, mouths, gestures and sounds from a folder or `.zip` without recompiling. To study, with these alternatives: (2) QML games or screens loaded from a folder, with a small controlled API so they cannot reach the robot or the system directly; (3) C++ plugins as shared libraries (`QPluginLoader`), which run unrestricted code and need matching Qt builds. Open question: who may install a pack (teachers or the administration only)


### Other robots

- [ ] Adapt the software to other robots (Otto with Arduino or ESP32)


### Application new features 🕒

- [ ] Implement the new firmware ZOWI_DESKTOP_FW (base firmware refactoring)

- [ ] Add new feature in mouth editor, showing the current mouth

- [ ] Implement button reading in the core

- [ ] Add more projects (inside Zowi, buttons, etc.)

- [ ] Design/create extra games

- [ ] Design/create extra sounds

- [ ] Testing, validating and improving


## Testing

- **Core unit tests** (`src/core/tests/`): `test_session_store`, `test_config_store`,
  `test_translation_engine`, `test_robot_commands`, `test_calibration_session`,
  `test_movement_sequencer`, `test_message_parser`, `test_robot_state`,
  `test_projects_store` — link only `zowi::core`, no Qt dependency.
- **CLI integration tests** (`src/cli/tests/`): Bluetooth (6 scripts) and USB (8 scripts) — require real hardware.
- **QML preview scripts** (`src/views/tests/`): Shell scripts to launch individual screens.
- Run tests: `ctest --test-dir build --output-on-failure`


## Technical notes

- Bluetooth Classic SPP only — BLE is not supported by Zowi's HC-06/HC-05 module.
- Firmware flashing uses the same STK500v1 protocol as the original Android app.
- Translations are loaded from `.json` files at runtime. Fallback: English.
- All robot images and UI assets come from the original Android project (`drawable-xxxhdpi`).
- GUI debug builds load QML from disk with hot-reload; release builds use `resources.qrc`.
- Runtime logs: `qDebug`/`qWarning` mirrored to stderr + per-day log file `ZowiDesktop-YYYY-MM-DD.log` in `<GenericDataLocation>/ZowiDesktop` (`~/.local/share/ZowiDesktop/` on Linux), appended to; files older than `log_keep_days` (30) days are deleted at start.


## Repository strategy (monorepo vs. multiple repos)

**Recommendation: keep a single monorepo with clean module boundaries; consider
splitting only if/when real Android/Web consumers appear.**

The repository is already a monorepo with decoupled modules: `zowi_core` is a
Qt-free static library, and the GUI (`-DZOWI_BUILD_GUI=OFF`) and CLI
(`-DZOWI_BUILD_CLI=OFF`) build independently. The Qt-free refactor
(`TranslationEngine`/`SessionStore` injection) makes a future split *possible*,
not *necessary* today.

Why a full split hurts more than it helps for a single maintainer:

- **Versioning and releases**: `core` would need its own semver/tags/CI
  publishing, and every change would force version bumps and release
  coordination across cli/gui/android/web. The release flow (AppImage, `.deb`,
  apt repo, gh-pages) is coupled to this repo.
- **Shared non-core code**: the GUI and CLI share `src/backends/` (`bt_qt`,
  `bt_serial`, `bt_serial_win`, `bt_native`) and `src/firmware/`. Splitting
  cli/gui into separate repos would either duplicate that code or require a
  fifth "backends" repo. Android and Web do not use the backends (they bring
  their own native Bluetooth/wasm), so `core` is the only genuinely shared
  piece.
- **Cross-repo coordination**: PRs touching several repos, submodules/
  FetchContent between them, more workflows. For a single developer the
  monorepo wins on simplicity; a split pays off with distinct teams or release
  cadences.

The one split that makes sense (deferred): extract `zowi_core` **alone**
(optionally with `protocol.h`/firmware) into its own repo consumable via
`FetchContent`/submodule. It is clean because core depends on nothing. Do this
only once a real Android/Web consumer exists — today all consumers are in-repo,
so a separate repo would be pure overhead.

Suggested split, if it ever happens:

| Repo | Content | Consumed by |
| --- | --- | --- |
| `zowi-core` | `src/core/` (API, protocol) | cli, gui, android, web |
| `ZowiDesktop` | GUI + CLI + backends + packaging | — |
| `ZowiAndroid` | Java/Kotlin app + JNI wrapper (core as submodule) | — |
| (web) | wasm/JS wrapper over core (core as submodule) | — |

Decision trigger: concrete Android/Web port plans, additional maintainers/teams,
or a problem the monorepo cannot solve (slower builds, permissions, history,
releases).