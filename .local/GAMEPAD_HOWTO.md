# Game controller support for the Gamepad screen — study

> Status: **planned in M13, not started** (written 2026-12-05). Nothing is
> implemented. It is listed in `docs/project/PLANNING.md` (M13). When work starts:
> add an item to `.local/TODO.md` (and update its Introduction), and move this
> file to `docs/project/` once it is real.

## Table of contents

- [Goal](#goal)
- [Reading the controller: options](#reading-the-controller-options)
- [Recommendation](#recommendation)
- [How it would fit in the app](#how-it-would-fit-in-the-app)
- [Suggested button map](#suggested-button-map)
- [Control from any screen (Settings option)](#control-from-any-screen-settings-option)
- [Keyboard control](#keyboard-control)
- [Risks and open questions](#risks-and-open-questions)

## Goal

Let the kids drive the robot from the Gamepad screen with a real game
controller (the kind they use for video games), on top of the on-screen buttons.

## Reading the controller: options

Qt does not help here: `QtGamepad` existed in Qt 5 but was removed in Qt 6, and
the project uses Qt 6.9 (Qt 5 only as a build option). Key events are no use
either, because a controller is not a keyboard.

| Option | Pros | Cons |
|---|---|---|
| **SDL2 (`GameController` API)** | Works on Linux (LliureX) and Windows. Maps Xbox, PlayStation, Switch and generic pads to one button layout. Detects plug/unplug while running. | New dependency: `build.sh`, `build.bat`, the Windows CI and the `.deb`/AppImage packages must include it. |
| **Own layer per platform** (evdev/joydev on Linux, XInput on Windows) | No new dependency. | Two implementations to maintain; non-Xbox pads give more trouble. |
| **System translates the pad into keys** (Steam Input, `antimicrox`) | No code. | Every user must set it up; not practical in a classroom. |

## Recommendation

SDL2 `GameController`. Only the controller subsystem is needed (no window, no
video), so the footprint is small.

## How it would fit in the app

- A `GamepadInputController` in `src/gui/` (the core stays Qt-free) reads the
  controller and fires the **same actions** as the buttons of `PadScreen`, so
  all the existing rules keep working with no duplicated logic.
- **No robot connected:** the same notice as the on-screen buttons
  ("connect the robot first", `connect_robot_first`).
- **Achievements:** the five locked movements stay locked while
  `achievements_lock_content` locks them.
- **Config key** (e.g. `gamepad_enabled`, default on) to switch it off, like
  `tooltips_enabled`; it must be documented in `docs/project/CONFIG_HOWTO.md`
  and kept in alphabetical order in `src/config.json`.
- **Kids-text rule:** any new message ("controller connected", "no controller
  found") is short, simple and friendly (see `AGENTS.md`), and goes into the
  five locale files.
- Hot-plug: a small notice when a controller connects or disconnects.

## Suggested button map

| Controller | Action |
|---|---|
| D-pad or left stick | Walk and turn |
| A, B, X, Y | Robot actions |
| Triggers | Speed (slow / medium / fast) |
| Shoulder buttons | Gestures and sounds |
| Start | Mouths |

The exact assignment is open: it has to be tested with kids.

## Control from any screen (Settings option)

Planned together with the controller itself (M13): a **Settings option** that
decides whether the gamepad — or, when there is none, the keyboard — can drive
the robot **even when the Gamepad screen is not on screen**.

- **Off (only on the Gamepad screen):** the controller or keys act only while
  the Gamepad screen is open (the same as the on-screen buttons).
- **On (from any screen):** the controller or keys move the robot wherever the
  user is (Home, Settings, a project…).
- **Fallback:** if no controller is connected, the keyboard takes its place
  (cursor keys / `W A S D` / `Q E`, like the CLI `control` command, TB6).
- **Config key** behind the option (e.g. `gamepad_global_control`), documented
  in `docs/project/CONFIG_HOWTO.md`; as with other options, the system file can
  force it.
- **Same rules as the buttons:** no robot connected → "connect the robot first";
  locked movements stay locked while `achievements_lock_content` applies.
- **Must stay quiet while it would get in the way** (to decide): text fields
  (renaming, registration), dialogs, and the games that already use the robot
  (Memory, Timeline, Zowi says, Mouths), where a stray press would break the
  game. The kid-friendly texts rule applies to the option's label and help.

## Keyboard control

> **Done (TN16):** the shared map is `zowi::keyTokenForChar` in `src/core`, used by both CLI readers and by `PadScreen.qml`. The "from any screen" Settings option is done too (TC32: `GlobalKeyControl`, `KeyActions`, keys `keyboard_global_control` / session `keyboardGlobalControl`); it is for the keyboard only, the physical controller is still open.

A second feature, independent of having a controller: drive the robot from the
**keyboard** in the app, with the same keys as the CLI `control` command.

- **What the CLI has today:** `src/cli/cli_util.{h,cpp}` reads keys from the
  terminal in raw mode (`termios`, ANSI escape sequences) and `readKey()` turns
  them into logical tokens (`up`, `down`, `left`, `right`, `turn_left`,
  `turn_right`, `speed_up`, `speed_down`, `quit`); the minigame in
  `src/cli/main.cpp` adds the mnemonic action letters (`j` jump, `u` up/down,
  `v` swing, `t` tiptoe swing, `f`/`r` flapping, `b`/`g` bend, `k`/`o` shake leg, `z` jitter,
  `1`/`2`/`3` crusaito / ascending turn).
- **Why the primitives cannot be called as they are:** they read the terminal,
  which only exists in the CLI. The GUI receives Qt key events
  (`Keys.onPressed` / `Shortcut`), not terminal bytes.
- **What can be shared:** the *map* from a key to a logical action. The idea is
  to move that map into `src/core` (Qt-free, so `zowi_cli` and the GUI both use
  it and a unit test covers it), and keep only the key *reading* in each
  consumer: terminal bytes in the CLI, `Qt.Key_*` in the GUI. The GUI side then
  fires the same actions as the `PadScreen` buttons.
- **Windows gap to close:** the Windows `readKey()` only maps arrows, `W A S D`,
  `Q E` and `+ -`; the POSIX one also has the action letters and `1 2 3`. Both
  readers must feed the shared map, so Linux, Windows and the GUI behave the
  same (a test should cover every key).
- **Same rules as the buttons:** no robot → "connect the robot first"; locked
  movements stay locked under `achievements_lock_content`.
- **With the controller:** the keyboard is the fallback when no controller is
  connected, and both obey the Settings option above (only on the Gamepad
  screen, or from any screen).
- **Open:** pressed-and-held behaviour (CLI sends one command per key press);
  keyboard layouts (WASD is physical on QWERTY, not on AZERTY — prefer key
  codes); Qt 5 build (`Qt.Key_*` is the same in both).

## Risks and open questions

- **Wayland:** SDL only gets controller events while the window has focus,
  unless the background-events hint is set. That is fine for this use.
- **Bluetooth:** the robot already uses the computer's Bluetooth. A Bluetooth
  controller shares the radio (possible interference or extra latency); a USB
  controller has no such problem.
- **Testing:** needs real controllers; automatic tests can only cover the
  mapping (button → action) if it lives in a Qt-free class.
- **Open questions:** hold-to-repeat while a button stays pressed? Should the
  stick send a continuous walk? Which controllers does the school have?
