# Testing

How ZowiDesktop is tested: the automated suites, the tests that need a real robot,
the fakes used to test the connection logic without hardware, and a manual checklist
for the parts that cannot be automated (mostly the GUI).

## Table of contents

- [Overview](#overview)
- [Running the tests](#running-the-tests)
- [Unit tests (core)](#unit-tests-core)
  - [What each test covers](#what-each-test-covers)
  - [Asserts must stay active](#asserts-must-stay-active)
  - [Fakes: backend and virtual clock](#fakes-backend-and-virtual-clock)
  - [Adding a unit test](#adding-a-unit-test)
- [CLI black-box tests (no robot)](#cli-black-box-tests-no-robot)
- [Hardware tests (real robot)](#hardware-tests-real-robot)
  - [Bluetooth](#bluetooth)
  - [USB](#usb)
- [Continuous integration](#continuous-integration)
- [Consistency checks against zowiLibs](#consistency-checks-against-zowilibs)
- [GUI testing](#gui-testing)
- [Manual test plan with a robot](#manual-test-plan-with-a-robot)
  - [Simulating a low battery](#simulating-a-low-battery)
  - [Checklist](#checklist)
- [Testing with an AI assistant](#testing-with-an-ai-assistant)
- [Known gaps](#known-gaps)

## Overview

| Layer | Where | Needs a robot | Runs in CI |
|-------|-------|---------------|------------|
| Unit tests of `src/core` (CTest) | `src/core/tests/` | No | Yes |
| CLI black-box tests (CTest `cli_blackbox`, `cli_blackbox_win`) | `src/cli/tests/blackbox/`, `scripts/test/` | No | Yes |
| CLI Bluetooth tests | `src/cli/tests/bt/` | Yes | No |
| CLI USB tests | `src/cli/tests/usb/` | Yes | No (smoke part only locally) |
| Catalog/constant mirrors vs zowiLibs | `scripts/verify_arduino_mirrors.sh` | No (needs a `zowiLibs` checkout) | No |
| GUI (QML screens) | `zowi_screen_preview`, manual | Partly | No |

Core stays Qt-free (see `AGENTS.md`): every test in `src/core/tests/` links only
`Zowi::core`, so the business logic (including the connection logic being moved out
of `RobotController`, see [ARCHITECTURE.md](ARCHITECTURE.md)) can be tested without
Qt, without a display and without hardware.

## Running the tests

```bash
# Everything that needs no robot: build the CLI, then white-box + black-box tests
./run-tests.sh
./run-tests.sh --verbose     # also print the black-box CLI detail
./run-tests.sh --no-build    # reuse an existing build
./run-tests.sh -5            # build against Qt 5 (Linux only)

# The lower-level equivalent
./build.sh --cli
ctest --test-dir build --output-on-failure

# One test
cmake --build build --target test_robot_link
ctest --test-dir build -R '^test_robot_link$' --output-on-failure
```

Notes:

- `build.sh` does not build the unit-test executables of targets it does not need;
  build them with `cmake --build build` (everything) or `--target test_<name>`.
- Tests are built when the CMake option `BUILD_TESTS` is `ON` (the default).
- Hardware tests are never part of `ctest`; see [Hardware tests](#hardware-tests-real-robot).
- With a robot plugged in over USB the no-hardware CLI tests still pass: the two USB
  "no port" cases are skipped with a warning (see
  [CLI black-box tests](#cli-black-box-tests-no-robot)). Unplug it to run them.

## Unit tests (core)

One executable per file in `src/core/tests/`, registered in
`src/core/tests/CMakeLists.txt`. They use plain `assert()`, no framework.

### What each test covers

| Test | Covers |
|------|--------|
| `test_session_store` | Saved session values (active Zowi address, name, appId, transport, battery) |
| `test_config_store` | Config loading, merging and the override layers (system file, environment, user file), and which layer files exist (`layerStatus`, for the status bar emoticons) |
| `test_translation_engine` | Locale loading, context lookups and the `en_US` fallback |
| `test_robot_commands` | Command catalog: moves, gestures, melodies, mouth patterns |
| `test_message_parser` | Robot → host frame reassembly (prefixed `&&…%%` and legacy lines, split chunks) |
| `test_robot_state` | Applying parsed messages to name / appId / battery |
| `test_connection_rules` | `computeSituation()` (all six situations), the low-battery warn-once rule, the connect timeout with a virtual clock |
| `test_robot_link` | `RobotLink`: identity polling, parsing, low battery, USB identity check, pause, disconnect, with a fake backend and a virtual clock |
| `test_transport_manager` | Transport availability, Auto/registered/explicit selection, hotplug (port vanishes / returns), recovery after a connect timeout, the registered transport never migrating |
| `test_usb_probe` | USB identity probe with fake serial backends and a virtual clock: request cadence, per-port timeout, next port, legacy reply, unopenable ports, cancel |
| `test_connection_controller` | `ConnectionController` with a fake platform, fake backends and a virtual clock: connect / disconnect, timeout to Demo and silent retry, USB hotplug and identity check (none for a robot being registered or with no saved name), low battery once, pause during the firmware restore, Standby, `stateJson()` |
| `test_firmware_restore` | The restore sequence with a virtual clock: battery wait (2 s), low-battery confirm / cancel, a battery already acknowledged by the Settings dialog skipping both, USB bootloader entry (+300 ms) and Bluetooth reconnect (800 ms, up to 10 s, 300 ms settle), failed upload, one restore at a time, cancel |
| `test_movement_sequencer` | Movement sequences |
| `test_calibration_session` | Calibration session state |
| `test_timeline_command`, `test_timeline_player`, `test_timeline_score` | Timeline: names <-> enums, durations and directions, every chip name resolving to its wire command (movements with direction, 13 gestures, 22 mouths, unknown names), expansion of repetitions with chip indexes, the host's next action after each `&&F`, playback and scoring |
| `test_mouths_game` | The Mouths game logic |
| `test_zowi_dice` | The dice game |
| `test_projects_store` | Projects catalog and progress |
| `test_ranking_store`, `test_ranking_online` | Local ranking, and the online ranking payloads/parsing (no network) |
| `test_achievements` | The 28 achievements, unlocking and locking rules, usage counters |

### Asserts must stay active

Release builds define `-DNDEBUG`, which turns `assert()` into a no-op: a test then
"passes" without checking anything. `src/core/tests/CMakeLists.txt` therefore adds
`-UNDEBUG` (`/UNDEBUG` on MSVC) for all tests. Keep it, and do not replace the
asserts with something that `NDEBUG` also disables. To confirm, look for `-UNDEBUG` in
`build/src/core/tests/CMakeFiles/test_<name>.dir/flags.make`.

### Fakes: backend and virtual clock

The connection logic receives its dependencies by injection, so tests control them:

- **`zowi::Scheduler`** (`zowi/scheduler.h`): clock plus one-shot timers. The GUI uses
  `QtScheduler` (QTimer). `test_robot_link.cpp` has `FakeScheduler`, a virtual clock:
  nothing fires until the test calls `advance(ms)`, so "after 1200 ms the poll
  repeats" or "after the timeout it falls back to Demo" are instant and exact.
- **`zowi::BluetoothApi`** (`zowi/bluetooth_api.h`): the transport. `FakeBackend` records
  every `send()`; tests inject incoming data with `inject()` or by calling the link's
  `onData()` / `onConnected()` / `onDisconnected()`.

Both fakes live in `src/core/tests/fakes.h` and are shared by `test_robot_link`,
`test_usb_probe` and any new connection test.

When writing tests for the connection logic, cover the cases that are hard to check
with a real robot: frames split in two chunks (as seen on real Bluetooth links:
`"&"` then `"&F%%"`), reconnect after a lost link, connect timeout falling back to
Demo, USB identity mismatch, transport lost, low battery warned once per drop.

### Adding a unit test

1. Create `src/core/tests/test_<topic>.cpp` with a `main()` that returns non-zero on
   failure (use `assert`).
2. Register it in `src/core/tests/CMakeLists.txt`:
   ```cmake
   add_executable(test_<topic> test_<topic>.cpp)
   target_link_libraries(test_<topic> PRIVATE Zowi::core)
   add_test(NAME test_<topic> COMMAND test_<topic>)
   ```
3. Link only `Zowi::core`. If a test needs Qt, the logic probably belongs in an
   adapter and should be tested another way.

## CLI black-box tests (no robot)

Bash scripts that drive the compiled `zowi_cli` as an external process and assert on
stdout, stderr and exit codes. They are in `src/cli/tests/blackbox/`:

| Script | Covers |
|--------|--------|
| `test_help.sh` | Every subcommand is documented in `--help` and lists its options |
| `test_session.sh` | `session` commands (show, clear, …) |
| `test_config.sh` | `config` commands |
| `test_logs.sh` | `logs` (both files, `--errors`, `--source`, `--tail`, `--day`) and the CLI's own daily log file, in a throwaway folder |
| `test_doctor.sh` | `doctor`: every group shown, exit codes 0/1/2, `--json` shape, failure outside the repository |
| `test_status.sh` | `status`: unchanged lines for a registered robot, plus transport, situation and last data |
| `test_connect_scan.sh` | `connect --scan` and `-n`: argument rules, refused before any Bluetooth access |
| `test_version.sh` | `version` and `version --check`: the form of the answer (0, 1 or 2), so it works offline too |
| `test_support.sh` | `support-bundle`: the expected entries, only the recent logs, `--days`, a bundle without logs |
| `test_translate.sh` | `translate` against `i18n/` |
| `test_failure_paths.sh` | Clean failures: empty session, unreachable robot, bad options |
| `test_failure_paths_win.sh` | The backend-agnostic failure paths used on Windows |

Orchestrators:

- `scripts/test/run-cli-blackbox.sh` (Linux, CTest entry `cli_blackbox`).
- `scripts/test/run-cli-blackbox-win.sh` (Windows, CTest entry `cli_blackbox_win`):
  only the backend-agnostic cases, because the WinRT/WinSerial backend output differs
  from Linux/BlueZ.

Environment: `ZOWI_CLI` (path to the binary, default `build/src/cli/zowi_cli`) and
`NO_BUILD=1` (skip the automatic build). The orchestrators point `XDG_CONFIG_HOME`
(`APPDATA` on Windows) to a throwaway directory, so these tests never touch your real
session data, and run from the repository root so `translate` and `config` find
`i18n/` and `src/config.json`.

**A robot plugged in over USB does not break them.** `test_failure_paths.sh` checks, among
other things, that `control` and `calibrate` over USB fail cleanly when there is no serial
port (steps 3 and 6). With a Zowi connected (a port such as `/dev/ttyUSB0` exists) those
commands would succeed, so the script detects a port with `zowi_cli ports`, prints
`WARN: a USB serial port is present … will be skipped` and marks both steps `skip`
instead of failing. `usb/test_control.sh` (also part of the no-hardware orchestrator) does the
same for its "non-existent port" case. To run them, unplug the USB cable (or any USB serial device); check
with `zowi_cli ports` or `ls /dev/ttyUSB* /dev/ttyACM*`. Other cases that expect an empty
session or no Bluetooth robot in range already use isolated state and unreachable
addresses, so they are not affected.

Add a case by dropping a `test_<topic>.sh` in `blackbox/` and adding a `run` line to
the orchestrator. See `src/cli/tests/README.md` for the details.

## Hardware tests (real robot)

These are opt-in, never run in CI, and some of them change the robot (name, firmware).
Power the robot on and charge it first.

### Bluetooth

`src/cli/tests/bt/` (BlueZ SPP over RFCOMM):

```bash
src/cli/tests/bt/run_all.sh               # only the paths that degrade gracefully
ZOWI_BT_FULL=1 src/cli/tests/bt/run_all.sh  # full suite, robot in range and paired
```

Scripts: `test_connect_rename.sh`, `test_control.sh`, `test_disconnect.sh`,
`test_install_alarm.sh`, `test_install_adivinawi.sh`, `test_restore_factory_firmware.sh`.

Flashing over Bluetooth binds an RFCOMM channel, so the CLI needs the capability, and
it must be re-applied after every rebuild:

```bash
sudo setcap cap_net_admin+ep build/src/cli/zowi_cli
# or: scripts/grant_bluetooth_cap.sh
```

### USB

`src/cli/tests/usb/` (serial TTY, e.g. `/dev/ttyUSB0`; no `CAP_NET_ADMIN`, but your
user must be in the `dialout` group):

```bash
src/cli/tests/usb/run_all.sh                        # smoke tests, no robot needed
ZOWI_USB_CONNECT=1 src/cli/tests/usb/run_all.sh      # connect / rename / disconnect
ZOWI_USB_FLASH=1   src/cli/tests/usb/run_all.sh      # restore / alarm / adivinawi flashing
```

Optional: `ZOWI_USB_TTY` and `ZOWI_USB_BAUD` (default 115200 for flashing), `ZOWI_CLI`.
Scripts: `test_ports.sh`, `test_usb_options.sh`, `test_connect_rename.sh`,
`test_control.sh`, `test_disconnect.sh`, `test_install_alarm.sh`,
`test_install_adivinawi.sh`, `test_restore_factory_firmware.sh`.

The command reference for USB testing, with the exact `zowi_cli` invocations, is in
[`docs/tests/TEST_ZOWI_CLI_HOWTO.md`](../tests/TEST_ZOWI_CLI_HOWTO.md).

## Continuous integration

All workflows are manual (`workflow_dispatch`); see
[WORKFLOWS_HOWTO.md](WORKFLOWS_HOWTO.md).

| Workflow | What it runs |
|----------|--------------|
| `.github/workflows/tests.yml` (Linux) | CLI-only build (`ZOWI_BUILD_GUI=OFF`), then `ctest`: unit tests + `cli_blackbox` |
| `.github/workflows/tests-windows.yml` | MSVC CLI build, then `ctest`: unit tests + `cli_blackbox_win` |
| `.github/workflows/linux.yml`, `windows.yml` | Full build (GUI + CLI) and packaging; the build itself is a smoke test |

CI never runs hardware tests.

## Consistency checks against zowiLibs

The mouth patterns, gesture and melody ids and command letters are mirrored by hand
from the Arduino sources. `scripts/verify_arduino_mirrors.sh` compares them with a
`zowiLibs` checkout (the same one `scripts/sync_firmware_from_zowiLibs.sh` uses,
`~/zowiLibs` by default) and fails when they drift. Run it after updating zowiLibs.
Firmware HEX files are synced with `scripts/sync_firmware_from_zowiLibs.sh`.

## GUI testing

There is no automated suite for the screens themselves. The GUI controllers and the update
check have unit tests in `src/gui/tests/` (`test_session_controller`, `test_online_ranking_client`,
`test_update_check`, `test_theme`). What exists:

- **`zowi_screen_preview`**: renders one QML screen headless (optionally to a PNG with
  `PREVIEW_GRAB_DIR`), useful to check layouts and resizing without a display. See
  [BUILD.md](BUILD.md).
- **`check_colors`** (CTest, `scripts/check_colors.py`): fails if a `.qml` file has a color literal or a
  `Config.get("color_...")`, or uses a `Theme` role that is not a `color_*` key (see [COLORS_HOWTO.md](COLORS_HOWTO.md)).
- **Themes**: `test_theme` checks the theme files (valid JSON, existing `color_*` keys, valid colors, WCAG contrast of the dark and high contrast ones) and that applying a theme changes and restores the colors. To look at one: `PREVIEW_THEME=dark` with `zowi_screen_preview`.
- **Before / after captures**: a change that must not alter the look (like moving colors to
  configuration) can be checked by rendering every screen with `zowi_screen_preview` and
  `PREVIEW_GRAB_DIR` before and after, and comparing the images pixel by pixel.
- **Logs**: `qDebug`/`qInfo`/`qWarning` go to stderr and to
  `~/.local/share/ZowiDesktop/ZowiDesktop-YYYY-MM-DD.log`; check them for QML warnings
  (missing images, binding errors) after a run.
- **Debug builds** load QML from `src/views/` on disk and hot-reload it.

Two traps when testing the GUI:

- Qt's QML disk cache is keyed by the binary date: **two builds with the same version
  run the old QML**. Delete it after a rebuild: `rm -rf ~/.cache/ZowiDesktop`.
- The target platform (LliureX 25) is Wayland with fractional scaling: check resizing
  with the real window, not only in the preview.

## Manual test plan with a robot

### Simulating a low battery

A robot at 60 % does not trigger the default threshold (50 %). Raise the threshold
above the real level instead of draining the robot. `low_battery_threshold` is shared
by the GUI and the CLI.

| Way | How | Needs |
|-----|-----|-------|
| Environment variable | `ZOWI_LOW_BATTERY_THRESHOLD=70 ./build/ZowiDesktop` | `allow_environment_config` enabled in `/etc/ZowiDesktop/config.json` |
| User file | `{ "low_battery_threshold": "70" }` in `~/.config/ZowiDesktop/config.json` | `allow_user_config` enabled in the system file |
| Compiled default | Edit `src/config.json` and rebuild | Revert it afterwards |

For only the restore confirmation dialog, `restore_simulate_low_battery` (temporary
key) forces it regardless of the real battery; it does not trigger the general warning
or the status bar. See [CONFIG_HOWTO.md](CONFIG_HOWTO.md).

Expected with threshold above the level: the status bar shows the low-battery state and
face, the warning appears once per drop (and again after reconnecting), firmware
restore/alarm asks for confirmation, and `zowi_cli restore`/`alarm` need
`--force-low-battery`.

### Checklist

Run it over Bluetooth and over USB when both are available. Steps that change the
robot are marked **(changes the robot)**.

**Connection and identity**

- [ ] First-time wizard: scan, pair, rename **(changes the robot)**, reach Home.
- [ ] Start with a registered Zowi: name, battery and state appear in the status bar.
- [ ] Reconnect after switching the robot off and on.
- [ ] No robot reachable: after `connect_timeout` the app falls back to Demo.
- [ ] Registered transport unavailable (USB unplugged, Bluetooth off): "transport lost".
- [ ] USB with a different robot than the registered one: a dialog appears on the current screen (Keep mine / Use this one) and the status bar shows "Other robot on USB" until it is unplugged; "Use this one" forgets the registration without renaming either robot and starts the wizard. `zowi_cli move` etc. fail with an error and send nothing.
- [ ] Forget the Zowi **(changes the robot)**: a confirmation modal appears first (Cancel does nothing); on Continue it returns to the factory name and the
      app goes back to the unregistered state.

**Battery**

- [ ] With the raised threshold: low-battery state, one warning per drop.
- [ ] Install the alarm firmware with low battery: the confirmation dialog appears,
      the cursor is the normal one and both buttons work; cancel aborts, confirm
      continues with the busy cursor.

**Firmware** (all **change the robot**)

- [ ] Restore factory firmware from Settings: a confirmation modal appears first (Cancel does
      nothing); with the battery below the threshold the same modal warns about it and, after
      Continue, there is no second question; then progress, success message, reconnection.
- [ ] Install the alarm firmware from the "Robot alarm" project.
- [ ] After a non-base firmware: the status bar shows "Reprogrammed".

**Screens**

- [ ] Splash: logo animation after 1 s, random on click (15 different ones), clicks ignored for 3 s with an arrow cursor, and the robot flashes when it can be clicked again.
- [ ] Home: games row and the two project rows resize with the window.
- [ ] Gamepad, Timeline, Mouths, Sounds, Calibration: commands reach the robot.
- [ ] Calibration pauses the data poll; leaving it resumes it.
- [ ] Calibration **(changes the robot)**: WARNING explains the neutral pose and the vibration; LEGS and FEET start from zero trims; Back goes one step back; Confirm shows the "Zowi is calibrated" celebration (random happy gesture, confetti, close after `calibrated_close_delay`) and unlocks "Balancing act" the first time.
- [ ] Achievements (use a fresh config folder, `XDG_CONFIG_HOME=/tmp/x`): the screen lists 28 in the order Robot, Movements, Animations, Games with the numbers of `achievements_*` in force; first connection (`hello`), a confirmed rename (`new_name`), USB and Bluetooth connections (`both_ways`), a project firmware install (`new_brain`), 10 different sounds (`dj`), 10 different mouths (`mouth_artist`), a Timeline sequence with a movement, an animation and a mouth (`choreographer`), 20 points in Memory (`memory_elephant`) and every project quiz (`top_student`) unlock; `podium` needs the world ranking.

## Testing with an AI assistant

If an assistant (such as Claude Code) is asked to run tests with a robot left powered
on, it can:

- run `zowi_cli` over Bluetooth or USB: read name, appId and battery, moves, sounds,
  mouths, session and status, achievements and ranking;
- raise `low_battery_threshold` and check that the CLI demands `--force-low-battery`;
- check reconnection, timeout and identity behaviour through the CLI output and the
  logs in `~/.local/share/ZowiDesktop/`;
- run the whole `ctest` suite.

It cannot see or click the GUI, and it cannot tell that the robot actually moved or
made a sound, only that the command was sent. Also:

- `setcap` needs `sudo`, so the user runs it (`! sudo setcap …` in the prompt).
- Anything that changes the robot (`rename`, `restore`, `alarm`, `session clear`,
  forgetting the Zowi) must be agreed beforehand: say whether it is read-only,
  rename-allowed, or reprogram-allowed.

## Known gaps

- The GUI has no automated tests; layout and the status bar are checked by hand.
- `RobotController` (the Qt facade) is not covered by automated tests: the Qt backends, the
  Bluetooth-adapter probe thread, the temporary-file copy and the blocking STK500 upload call
  can only be checked with a robot. Everything decided in core is unit-tested.
- Hardware tests are not in CI and need a robot, a free serial port or a paired
  Bluetooth device, and the `cap_net_admin` capability for Bluetooth flashing.
- Windows hardware paths (`bt_native`, `bt_serial_win`) are only built in CI, not tested
  against a robot automatically.
