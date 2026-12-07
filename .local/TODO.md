# TODO LIST

## Contents

- [Legend](#legend)
- [Introduction](#introduction)
- [Identified bugs](#identified-bugs) (TB)
- [Changes](#changes) (TC)
- [New features](#new-features) (TN)
- [Improvements](#improvements) (TM)

## Legend

Item numbering: **TB** = bug, **TN** = new feature, **TC** = change, **TM** = improvement. Each series starts at 1 and numbers are not reused (completed items count too).

## Introduction

Pending items (`[ ]`) and the recommended order to implement them, from most to least priority. There are **no open bugs** (TB) right now, so nothing critical is blocking; the order goes from what is needed for a safe public release, to behaviour changes.

1. **TN9** — Privacy policy and personal data in the README. Small, and needed before the first public 1.0 alpha (the online ranking handles player data).
2. **TN8** — Alarm threshold at 20% in the new firmware. Small and affects how the robot behaves when the battery is low; best done together with the next firmware build.
3. **TM2** — Firmware command to read the four trims. Improves calibration (no jump to 90°, cancel restores values); it goes in the same firmware build as TN8, so do both together.
4. **TN16** — Keyboard control of the robot in the app. A new feature of M13, so it comes after the items needed for a safe release; it shares its key map with the CLI (which also closes the Windows gap: the action letters only work on Linux today) and prepares the controller support.
5. **TN17** — CLI diagnostic commands. A feature of M13 to be tackled soon; `config sources` and `logs` first, then `doctor`. It does not depend on the items above (TN16 works on the CLI key reader; this one on config, logs and checks), so it can be done before TN16 if it is needed sooner.

**Postponed:** **TN12** (in-app configuration screen) waits until the use of the app grows and it is considered worthwhile; today it takes too much effort for little benefit. It is not part of the order above.

## Identified bugs

- [X]  **TB1.** On starting ZowiDesktop, the status bar remains on "Connecting..." indefinitely. It should attempt to connect using the configured transport for a limited time. If connection is not possible (auto, USB or Bluetooth), the status bar should indicate this.
- [X]  **TB2.** In docs/tests there is a ZOWILIB_HOWTO that should be referenced with TEST_ at the beginning.
- [X]  **TB3.** If the robot's firmware has been modified (by bitbloq, for example), renaming fails.
- [X]  **TB4.** Attempting to rename Zowi to the name it already has fails.
- [X]  **TB5.** When starting the application with a registered robot, the battery percentage is not displayed.
- [X]  **TB6.** In the Zowi CLI `control` command, map the cursor keys and A,W,S,D,Q,E as follows:
  - Forward: up arrow or W. Corresponds to WALK FORWARD.
  - Backward: down arrow or S. Movement: WALK BACKWARD.
  - Left: left arrow or A. Movement: MOONWALKER LEFT.
  - Right: right arrow or D. Movement: MOONWALKER_RIGHT.
  - Turn left: Q. Movement: TURN_LEFT.
  - Turn right: E. Movement: TURN_RIGHT.
- [X]  **TB7.** In `src/views/main.qml`, the line `rootNotice.show("Robot already named \"" + Robot.deviceName + "\". Keeping it.")` needs internationalization.
- [X]  **TB8.** When a robot is registered but none is available via USB or Bluetooth, the application stays on "Connecting..." forever; it should time out after about 10 seconds and enter "demo mode".
- [X]  **TB9.** When no robot is found in the scan window, the robot list should not be displayed. Show it only when at least one robot is found. If no robot is found after a while, show a message in that area.
- [X]  **TB10.** Investigate why Zowi must be renamed twice during registration.
- [X]  **TB11.** In the Adivinawi project, the firmware upload button and messages said "alarm"; they now say "Adivinawi" (project-specific text, with translations).
- [X]  **TB12.** Timeline: possible failure when the sequence ends with a movement. After the last `&&F` of a movement, the host does nothing: the final Stop is not sent and `sequenceCompleted` is not emitted (score and ranking); this happens only if the sequence ends with a movement rather than an animation or a mouth. Detected by reading the code while moving the logic to core (TM1), not reproduced with a robot; the `ack_last_movement_is_nothing` test (`test_timeline_player`) captures the current behavior and must be changed when fixing it. Test a sequence ending in a movement and, if confirmed, fix it (see `.local/ROBOT_CONTROLLER_REFACTOR.md`).
- [x]  **TB13.** With the USB transport registered to one robot, connecting a different robot is not handled clearly. The core detects it (USB identity check): `RobotController` disconnects and emits `usbIdentityMismatch`, but the only notice is a handler in `SettingsScreen.qml`, so the message shows only while Settings is open. Expected: a clear warning on any screen; a defined outcome (keep the registered robot, do not control the other one, and say so); and a clear error in the CLI when a different robot answers on the port. To check: what the status bar and situation show afterwards, and whether the app retries the connection in a loop.
   Fixed: `RobotController` keeps `usbMismatch`/`usbMismatchName` (no retry; cleared on unplug or when the registered robot answers); `main.qml` shows a dialog on any screen (keep, or forget the registration without renaming and run the wizard for the plugged robot) and the status bar shows "Other robot on USB"; the CLI (`control`, `calibrate`, `rename`, `shell`, one-shot commands) refuses over USB with an error and sends nothing. Detection is by name only. Not tested with two real robots.
  Fixed: `TimelinePlayer::onFinalAck()` returns `TimelineNext::Finished` when the last movement ends the sequence, and `TimelineController` sends the final Stop and emits `sequenceCompleted`.
- [X]  **TB14** It is suposed that, when conecting to robot using bt transport, the issue TB13 can not happen. Verify.
- [X]  **TB15.** Restoring the window after maximizing did not return to its start-up size (the size bindings were lost when the compositor resized it). It now goes back to the size and position it had at launch. Not tested on Wayland/LliureX.

## Changes

- [X]  **TC1.** Replace the "back" arrow with the "back" button (left-arrow image) used in the original Android app.
- [X]  **TC2.** Add a language change option in settings (return to the splash screen).
- [X]  **TC3.** Add command-line help to the available scripts.
- [X]  **TC4.** Review the current scripts (`/scripts` and `/packaging`) and check whether all necessary scripts exist, for example to run a release.
- [X]  **TC5.** Access the ranking from the home screen.
- [X]  **TC6.** Reduce project explanatory text to 85% of the screen (or another suitable percentage).

- [-] **TC7. (Discarded due to complexity: ~15 modals with different content and no QML tests; keep the existing ones.)** Unify all project modals in one reusable QML component (several currently share a similar style: the low-battery confirmation in `FirmwareInstallOverlay`, `ConfirmOverlay`, `AchievementUnlockDialog`, `RankingDialog`, the movement and mouth selectors, etc.), with a consistent appearance, dimmed background, Esc to close and no window-type popups (Wayland).

- [X]  **TC8.** In low-battery warning modals (install/restore firmware), the buttons should say "Continue" and "Cancel" (currently "Yes" / "No", the generic `confirm` / `cancel` keys in each screen using `FirmwareInstallOverlay`: `ProjectScreen.qml`, `SettingsScreen.qml`), with translations. Keep this in mind when unifying modals (TC7).
- [X]  **TC9.** Add a confirmation dialog when restoring factory firmware (Settings), shared with the low-battery warning: the user confirms only once (also when installing firmware from a project); if the battery is already known to be low, the same dialog warns the user and restore does not ask again.
- [X]  **TC10.** Add a confirmation dialog when forgetting Zowi (Settings: "Forget Zowi" and the "forget and set up again" action), which currently runs immediately on clicking. Explain that this removes the robot's registration from the app and restores its factory name if the robot can be connected. Reuse `ConfirmOverlay` (see TC7 and TC8).
- [X]  **TC11.** Change achievements button icon in home screen from a cup to a bunch of coins
- [X]  **TC12.** Games (Memory and Draw-the-mouths): two states, "playing" / "not playing". Both can be opened without a robot but cannot be played: Play and the controls show "connect the robot first"; the move panel and the drawing grid stay off until Play. Memory and Draw-the-mouths footers re-laid out with a free strip for the message bar.
- [X]  **TC13.** Games ask for confirmation (kid-friendly wording) before Back or closing the app throws away a running game. Rule added to `AGENTS.md`.
- [X]  **TC14.** Review every user-facing text so it suits children of about 12 (short, friendly words, no jargon) in the five languages. Done for Settings, status bar, rename wizard, calibration, projects, mouth editor and timeline; later texts must follow the same rule.
- [X]  **TC15.** Keyboard switches for the achievements layer: `Ctrl+Shift+L` (lock content) and `Ctrl+Shift+A` (layer on/off), run-time only, announced in the message bar with new colors `color_bg_notice` / `color_text_notice`. The shortcuts only exist when the system file sets `achievements_allow_shortcuts` (default `false`, system-only like `allow_user_config`).
- [X]  **TC16.** The Gamepad opens without a robot; any press on it without a robot shows "connect the robot first" (same message as the games).
- [X]  **TC17.** Tooltips (`HoverTip` component) on the Gamepad buttons, the games' help/ranking buttons, the Home corner buttons and the Back arrow; switch `tooltips_enabled` (default `true`). Also on the Home game/project tiles and the Settings button. Buttons with a written label (Play, Continue, Install…) deliberately have none. Still without tooltips: Timeline selectors and chips beyond the existing ones, Calibration +/- buttons, Mouth editor, Sounds, Ranking dialog; review them if wanted.
- [X]  **TC18.** Clicking the player chip of the status bar opens the ranking dialog (not while a Memory / Draw-the-mouths round is running).

## New features

- [X]  **TN1.** When "forgetting Zowi", issue a factory rename (original name 'Zowi') if a connection to the robot is possible.
- [X]  **TN2.** When connecting a new Zowi, it may already have a non-default name from a previous connection. In that case the wizard will not ask for a rename and will go straight to the home screen.
- [X]  **TN3.** Add a `clear` command to `zowi_cli session` to clear all stored session values.
- [X]  **TN4.** The DEV window can be shown/hidden with Ctrl+D on any screen. It is a panel inside the main window, movable and resizable on all four sides/corners, with persistent geometry (centralized in main.qml, not per screen).
- [X]  **TN5.** Add two rename functions, according to zowiLibs, to specify the factory name ($) or an unnamed robot (#). Test whether they work.
- [X]  **TN6.** Check that the maximum name length for the `rename` command is 10 characters, as verified in zowiLibs. (Firmware: 11-byte buffer with no room for the terminator → 10 bytes; accented characters count as 2. Validated in core, CLI and wizard.)
- [X]  **TN7.** The "Robot alarm" project's "action" reprograms the robot with the alarm firmware (`ZOWI_Alarm_v2.hex`) from the project window (`ProjectScreen`), with progress and low-battery confirmation (the same `FirmwareInstallOverlay` as Settings restore).
- [ ]  **TN8.** When the new firmware is programmed, lower the battery threshold at which the robot enters the alarm state to 20% (currently 50%).
- [ ]  **TN9.** Add information about the privacy policy and personal data handling to the README.
- [X]  **TN10.** Show an emoticon in the status bar when system configuration exists in `/etc/ZowiDesktop/` and a different one when user configuration exists in `~/.config/ZowiDesktop/`, so the active configuration layers are visible at a glance (see `docs/project/CONFIG_HOWTO.md`).
- [X]  **TN11.** Implement the USB connection and test the full application flow (Windows).
- [-]  **TN12. (Postponed until the use of the app grows and it is considered useful: too much effort for little benefit today.)** Add a user and system configuration screen inside the app (writes `~/.config/ZowiDesktop/config.json` and `/etc/ZowiDesktop/config.json`). The system must permit settings changes: only settings enabled at system level (`allow_user_config`) may be edited; otherwise the screen prevents editing and explains why. To be decided: editable keys, `/etc` permissions, applying changes live or on restart, and displaying which layer defines each value (see TN10).
- [-]  **TN13. (Discarded 2026-12-04: not worth it for now. Studied: a 4th component of the total, `round(100 × earned / 28)`, credited to the active player, excluding the easter egg and `unlock all`; it needs a server change (field, D1 column, Worker deploy). Achievements stay apart from the ranking.)** Make achievements give points. Study how first: a fixed bonus per achievement added to the ranking total, or a separate achievements score shown next to it, or keep them apart. Today the total is the normalised sum of the three game bests (`RankingStore`) and achievements live in their own file, so the change touches the total formula and the online ranking server, which validates a plausible maximum score. The status bar already shows the current player and total (`status_bar_show_player`).
- [x]  **TN14.** Colour themes: let the user change the colours of the app through themes (a named set of the `color_*` keys), and keep the chosen theme between runs (session or user config, not only the compiled `config.json`). TM3 is done: every colour is a `color_*` key read through the `Theme` module (`Theme.setColor(role, value)` repaints the open screens); see `docs/project/COLORS_HOWTO.md`. Decide where themes live (files shipped with the app plus the user's own), how the choice is stored, whether there is a picker in Settings, and a high-contrast theme for accessibility.
- [x]  **TN15.** Configurable start-up behaviour in `config.json`: today, after the splash screen, the app tries to connect to the registered robot straight away. Add an option so that the connection is made at the user's discretion: by default (new mode) the app does **not** connect, but shows the registered Zowi's information (name, transport, last known battery) or says that no Zowi is registered, and the user connects when they choose. To study: the key name and values (e.g. automatic / manual) and its default; how it fits the `RobotController` situation state machine (a new "not connected yet" state, or Disconnected with no retry); the status bar text; where the "Connect" action goes (home screen, status bar and/or Settings); what happens to screens that need the robot while not connected; the Demo mode interaction (TB8 timeout); the CLI (probably unaffected); document the key in `docs/project/CONFIG_HOWTO.md` (keys in alphabetical order) and `docs/project/TRANSPORT_HOWTO.md`.
  Done: `startup_connect` (default off) + Settings option; new `Standby` situation. Not tested with a real robot. Design in `docs/project/ARCHITECTURE.md`.
- [ ]  **TN16.** Keyboard control of the robot in the app (M13), with the same keys as the CLI `control` command (arrows / `W A S D`, `Q E`, `+` `-` and the action letters). The CLI primitives (`cli_util`: raw terminal, `readKey()`) cannot be called from the GUI, which gets Qt key events; share instead the **key → logical action map**, moved into `src/core` (Qt-free, with a unit test), keeping only the key reading in each consumer. Same rules as the Gamepad screen buttons (no robot → "connect the robot first"; locked movements stay locked under `achievements_lock_content`). It will later obey the Settings option that lets the gamepad/keyboard drive the robot from any screen (see M13 in `docs/project/PLANNING.md`), which must stay quiet in text fields, dialogs and running games. To decide: hold-to-repeat, keyboard layouts (use key codes, not letters). **Also fixes a Windows gap:** `readKey()` in `src/cli/cli_util.cpp` only maps arrows, `W A S D`, `Q E` and `+ -` on Windows, while the POSIX version also has the action letters (`J U V F R T B G K O`) and `1 2 3`, so the CLI help promises keys that do nothing on Windows. Goal: Linux and Windows (and the GUI) run the same functions whenever possible, so both CLI readers must feed the one shared map and a test must cover every key. Details in `.local/GAMEPAD_HOWTO.md`.
- [ ]  **TN17.** CLI diagnostic commands (M13): `config sources` (value and origin of every key), `logs` (path, tail, day, errors, source; the CLI now writes its own daily log `ZowiCLI-YYYY-MM-DD.log`), `doctor` (read-only checks for Bluetooth, USB permissions, config, data files; exit codes 0/1/2, `--json`; Linux first, then Windows with the same list), extended `status` (situation, transport, time since the last message), `version --check`. Plan in phases, with files and tests, in `.local/CLI_DIAGNOSTICS.md`; short description in `docs/project/ZOWI_CLI_HOWTO.md` ("Planned diagnostic commands"). Decided: the CLI writes its own log (`ZowiCLI-YYYY-MM-DD.log`), with the same creation and deletion policy as the GUI's (one file per day, append mode, never deleted). Left pending, not part of this task: a `support-bundle` command (one file with the diagnostics, logs without personal data and config, to attach to a bug report); explained in `.local/CLI_DIAGNOSTICS.md`. Known gaps found while reading the code: the config origin is not tracked, the CLI writes no log file (to be added), the CLI reads the compiled config by a relative path, and the update check lives in QML/JS.

## Improvements

- [X]  **TM1.** Move `TimelineController` logic to core (currently about 200 of its 422 lines do not need Qt): name -> command resolution (movements, gestures, mouths; includes the reverse diagonal mouth's magic number, duplicated in `MouthSelectorContent.qml`), chip <-> command conversion, duration in ms and allowed directions, repeat expansion, and the decision of what to do after each ack. Leave only the Qt glue (timers, `sendData`, signals) and add tests. Details in `.local/ROBOT_CONTROLLER_REFACTOR.md`.
- [ ]  **TM2.** New firmware (ZOWI_DESKTOP_FW): add a command that returns the four stored trims. With it the calibration could start from the robot's real trims (no jump to 90° on "Continue"), restore them on cancel, and show the current values. Today the firmware cannot read them; see `docs/project/screens/SCREEN_CALIBRATION.md`.
- [x]  **TM3.** Review the whole app so that every colour it uses is configurable. Today many screens use literal colours (e.g. `#2d5a2d`, `#ffffff`, `#21a69b`, `#e67e22` appear over a hundred times as fallbacks or fixed values) and the configurable `color_*` keys of `config.json` only cover part of them. List the colours in use, group them by purpose, add the missing `color_*` keys (alphabetical in `config.json`, documented in `CONFIG_HOWTO.md`) and replace the literals in the QML. Prerequisite of TN14.
