# Game controller

> Status: **implemented** (TN26, 2026-12-16; released in 0.14.1). Tried with a real controller over
> USB and Bluetooth on Linux (X11); not tried on Windows or Wayland yet.
> Started as a study in `.local/` (M13); the keyboard part came first (TN16, TC32).

## Table of contents

- [What it does](#what-it-does)
- [Button map](#button-map)
- [Where it works](#where-it-works)
- [How it is built](#how-it-is-built)
- [Configuration](#configuration)
- [Building and packaging](#building-and-packaging)
- [Risks and open questions](#risks-and-open-questions)

## What it does

The kids can drive Zowi with a real game controller (the kind they use for video
games, over USB or Bluetooth) on top of the on-screen buttons and the keyboard.
Holding a button repeats the move, like holding an on-screen button; letting go
stops the robot. A short notice says when a controller is plugged in or unplugged,
and while one is plugged in the status bar shows a 🎮 chip next to the ⌨️ keyboard
one (its tooltip says whether it works from any screen, and names the controller;
see [STATUSBAR_HOWTO.md](STATUSBAR_HOWTO.md#chips)).

## Button map

Xbox layout; SDL maps PlayStation, Switch and generic pads to it (A = bottom face
button, B = right, X = left, Y = top). The map lives in the core
(`zowi::gamepadTokenForButton`, `src/core/src/gamepad_map.cpp`) and uses the same
tokens as the keyboard, so `KeyActions.qml` turns both into commands.

| Controller | Token | Action |
| --- | --- | --- |
| D-pad up / down, left stick up / down | `up` / `down` | Walk forward / backward |
| D-pad left / right, left stick left / right | `turn_left` / `turn_right` | Turn |
| Left / right shoulder (LB / RB) | `left` / `right` | Moonwalker left / right |
| A | `move_11` | Jump |
| B | `move_5` | Up and down |
| X | `move_15` | Bend |
| Y | `move_8` | Swing (locked until its achievement, like its button) |
| Right / left trigger (RT / LT) | `speed_up` / `speed_down` | Faster / slower |
| Start, Back, Guide, stick clicks | — | Nothing (gestures, sounds and mouths are left for later) |

The stick has a dead zone with hysteresis (`StickDirection`: a direction starts past
0.5 and lasts until it comes back under 0.3); the analog triggers act as buttons with
the same thresholds (`triggerPressed`). Both are covered by `test_gamepad_map`.

## Where it works

- **Gamepad screen:** always (no option). `main.qml` forwards each token to
  `PadScreen.pressToken(token, "pad:<token>")` / `releaseId(...)`, the same path as the
  keys (`"key:<code>"`): same lights on the buttons, same notices, same rules (no robot
  → "connect the robot first"; locked moves stay locked). One key or button at a time.
- **Other screens:** only with the Settings option **"Control with a game controller
  from any screen"** (`gamepad_global_control`, session `gamepadGlobalControl`), which
  is separate from the keyboard option. A second `GlobalKeyControl` (`padControl` in
  `main.qml`) handles it, on the same screens as the keyboard (Home, Settings, Sounds,
  Mouths, Gestures; never in games, projects or the wizard), only with a robot.
- **Never** while the window is not active or a dialog holds the focus (the focus is
  outside the stack): `main.gamepadInputAllowed`. When it turns false everything held
  is released (`Gamepad.releaseAll()`), so the robot stops.
- The Settings option is only listed when `Gamepad.supported` is true.

## How it is built

- **Core (Qt-free):** `zowi/gamepad_map.h` — the button map, the stick direction and
  the trigger thresholds. Test: `src/core/tests/test_gamepad_map.cpp`.
- **GUI:** `GamepadController` (`src/gui/controllers/`, `Gamepad` in QML) reads the
  controller with SDL2's GameController API (only that subsystem: no SDL window or
  video), polled every 16 ms with a `QTimer`. It emits `pressed(token)` /
  `released(token)`, `plugged(name)` / `unplugged()` and has `supported`,
  `connected` and `name`. One controller at a time: the first one plugged in; when it
  goes, another one still plugged in takes its place. A token held from two places
  (D-pad and stick) is only released when both let go.
- **QML:** `PadScreen.pressToken` / `releaseId`, `GlobalKeyControl.pressToken` /
  `releaseId` (shared by the keyboard and the controller), the routing in
  `main.qml` (`Connections { target: Gamepad }`) and the Settings row.
- SDL hints: `SDL_HINT_NO_SIGNAL_HANDLERS` (Qt owns the signals) and
  `SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS` (there is no SDL window);
  `SDL_MAIN_HANDLED` so SDL does not replace `main()` on Windows.
- Devices that SDL does not know as game controllers (no mapping) are ignored.

## Configuration

| Key | Default | Meaning |
| --- | --- | --- |
| `gamepad_enabled` | `true` | `false` switches the controller off completely |
| `gamepad_global_control` | `false` | Default of the "from any screen" option |

Both are documented in [CONFIG_HOWTO.md](CONFIG_HOWTO.md).

## Building and packaging

- SDL2 is **optional** at build time (`ZOWI_WITH_GAMEPAD`, on by default). Without it,
  CMake warns and `GamepadController` builds as a stub (`supported` false).
- **Linux:** `libsdl2-dev` to build (added to `debian/control`, the Linux workflow and
  `BUILD.md`); the `.deb` depends on the runtime library through `${shlibs:Depends}`;
  linuxdeploy bundles it in the AppImage. Jammy's SDL2 2.0.20 `sdl2-config.cmake`
  already defines `SDL2::SDL2`; for older config files that only set variables, the
  top-level `CMakeLists.txt` wraps them in that target. How to install it on a
  development machine (including the LliureX 23 dependency clash) is in
  [BUILD.md → Game controller library (SDL2)](BUILD.md#game-controller-library-sdl2).
- **Windows:** when SDL2 is not found and `FETCHLIBRARIES` is on, CMake fetches the
  official prebuilt `SDL2-devel-<version>-VC.zip` and copies `SDL2.dll` next to
  `ZowiDesktop.exe` after the build; the workflow and `build-portable.bat` copy it to
  the package.
- Permissions: on Linux the controller's `/dev/input/event*` node is given to the
  logged-in user by systemd (`uaccess`), so no group is needed.

## Risks and open questions

- **Tried on Linux only** (2026-12-16: USB and Bluetooth controller, X11 session; it
  works as expected). Not tried on Windows or Wayland yet; report incidents there as
  GitHub issues.
- **Bluetooth:** a Bluetooth controller shares the radio with the robot (possible
  interference or extra latency); a USB controller has no such problem.
- **Open:** a continuous walk with the stick, gestures / sounds / mouths on Start and
  the shoulder buttons, and which controllers the schools have. The map has to be
  tested with kids.
