# SCREEN_PAD — PadScreen.qml

> Interactive gamepad: movement pad (left), action pad (right) and the central
> column **mouths → animations → sounds → speed**. It is the main live-control screen,
> equivalent to the Android app's gamepad.

- **File:** `src/views/screens/PadScreen.qml`
- **i18n context:** `"PadScreen.qml"`
- Pushed by `HomeScreen.gamepadClicked`.

## Table of contents

- [Signals](#signals)
- [QML context used](#qml-context-used)
- [Commands sent](#commands-sent)
- [Keyboard control](#keyboard-control)
- [Implementation notes](#implementation-notes)
- [Related pickers](#related-pickers)

## Signals

| Signal | Emitted by | Consumed in |
|--------|-----------|-------------|
| `mouthScreenRequested()` | mouths button | `main.qml`: push→ Mouth (MouthScreen.qml) |
| `gestureScreenRequested()` | animations button | `main.qml`: push→ Gesture (GestureScreen.qml) |
| `soundScreenRequested()` | sounds button | `main.qml`: push→ Sounds (SoundsScreen.qml) |
| `backClicked()` | inherited from `ScreenTemplate` | `main.qml`: `stack.pop()` |

## QML context used

- `Robot`: `connected`, `sendData(cmd)`, `setDataPollingEnabled(false/true)`.
- `Commands`: the builder object — every movement/stop command goes through it.
- `Achievements`: `locking`, `unlockedIds`, `gamepadOpened()`, `showLockedHint(id)`.
- `Config.get(...)`: theme colors (`color_bg_connected`, `color_primary`).
- `Translator` (via `tr()`); speed names come from `PadScreen.qml` keys.

## Commands sent

| Control | Builder | Wire command (medium speed) |
|---------|---------|------------------------------|
| Up | `Commands.walkForward(speed)` | `M 1 <T>\r` |
| Down | `Commands.walkBackward(speed)` | `M 2 <T>\r` |
| Turn left / right | `Commands.turnLeft/Right(speed)` | `M 3/4 <T>\r` |
| Moonwalker left / right | `Commands.moonwalkerLeft/Right(speed, 30)` | `M 6/7 <T> 30\r` |
| Bend | `Commands.bendForward(speed)` | `M 15 <T>\r` |
| Shake leg | `Commands.shakeLegLeft(speed)` | `M 17 <T>\r` |
| Up/down | `Commands.updown(speed, 15)` | `M 5 <T> 15\r` |
| Jitter | `Commands.jitter(speed, 15)` | `M 19 <T> 15\r` |
| Swing | `Commands.swing(speed, 15)` | `M 8 <T> 15\r` |
| Flapping | `Commands.flappingLeft(speed, 30)` | `M 12 <T> 30\r` |
| Crusaito | `Commands.crusaitoForward(speed, 30)` | `M 9 <T> 30\r` |
| Stop (on release) | `Commands.stop()` | `S\r` |

All **hold-repeating**: `startHold()` sends immediately and restarts
`repeatTimer` (200 ms) while held; `stopHold()` stops the timer and sends `S`.

## Keyboard control

The screen takes the keyboard as well (TN16), with the same keys as the CLI
`zowi_cli control` command. The key → action map is shared: printable keys are
resolved by `zowi::keyTokenForChar` in `src/core` (`key_map.h`, covered by
`test_key_map`) and reach QML through `Commands.keyToken(text)`; the arrow keys
are mapped in `PadScreen.qml`.

| Keys | Action |
|------|--------|
| Up / `W` · Down / `S` | Walk forward · backward |
| Left / `A` · Right / `D` | Moonwalker left · right |
| `Q` · `E` | Turn left · right |
| `+` · `-` | Speed up · down (slow → medium → fast) |
| `U` · `V` · `J` · `T` | Up/down · swing · jump · tiptoe swing |
| `F` · `R` | Flapping left · right |
| `B` · `G` | Bend forward · backward |
| `K` · `O` | Shake leg left · right |
| `Z` | Jitter |
| `1` · `2` · `3` | Crusaito forward · backward · ascending turn |

- Hold a key to repeat, like holding a button; one key at a time. Keys with
  Ctrl / Alt / Meta are ignored (the `Ctrl+Shift` shortcuts keep working).
- Same rules as the buttons: no robot → "connect the robot first"; locked
  movements stay locked (each family uses the achievement of its button:
  `swing`, `crusaito`, `flapping`, `shake_leg`).
- Moves without an on-screen button (jump, tiptoe swing, bend backward,
  ascending turn, and the right/backward variants) are only reachable with the
  keyboard.
- **Visual feedback:** the button of a held key shows its pressed image (the same as a mouse press: direction, turn and action buttons; `heldToken` / `keyHeld`), and the speed button bumps briefly (`speedFlash`) when `+` / `-` change the speed. Moves without a button (jump, tiptoe swing, ascending turn) show nothing.
- **Locked buttons:** an action whose achievement is not earned (only while the achievements layer locks content: shake leg, jitter, swing, flapping, crusaito) is dimmed (40 %) and shows a padlock emoticon (🔒, the `LockBadge` component) over it: 50 % of the button size (it follows the window size), centred and not dimmed. Each locked button sits inside a plain `Item` so the dimming does not reach the padlock (a child inherits its parent's `opacity`).
- **Stuck keys:** the held key is released (robot stopped) when the screen loses focus or is closed; pressing a button with the mouse gives the focus back to the keyboard.
- **From other screens:** the Settings option "Control with the keyboard from any screen" (`keyboard_global_control`, off by default) makes the same keys work on Home, Settings, Sounds, Mouths and Gestures (`GlobalKeyControl`; never in games, projects, the wizard, dialogs or text fields, and only with a robot). The key table is shared in `KeyActions.qml`. With the option on, every key also shows a notice (orange on white) and the button of the key, big in the middle of the window (`KeyEffect`, size `keyboard_effect_size`), also on this screen. The speed set with `+` / `-` is kept separately from this screen's.
- **Game controller:** a real controller works here always (no option needed): `main.qml` forwards its tokens to `pressToken(token, "pad:<token>")` / `releaseId`, the same path as the keys (`"key:<code>"`), so it lights the same buttons, shows the same notices and follows the same rules. Its own Settings option makes it work from other screens too. Button map and details in [GAMEPAD_HOWTO.md](../GAMEPAD_HOWTO.md).

## Implementation notes

- **Speed modes** (`MovementSpeed`): slow = 2000 ms, medium = 1000 ms, fast =
  700 ms (larger period = slower gait). The speed button is an overlay of three
  images toggled by `visible`.
- **Achievements lock five movement buttons:** Shake leg (`shake_leg`), Jitter
  (`jitter`), Swing (`swing`), Flapping (`flapping`) and Crusaito (`crusaito`) are
  drawn at 35 % opacity and ignore presses until their achievement is earned (only
  while `Achievements.locking`); pressing one shows how to unlock it. See
  [../ACHIEVEMENTS_HOWTO.md](../ACHIEVEMENTS_HOWTO.md). `Component.onCompleted` also
  calls `Achievements.gamepadOpened()` (first visit, counts for `shake_leg`).
- Central column order (top → bottom): **mouthsBtn → animsBtn → soundsBtn → speedControl**.
- `Component.onCompleted`: `Robot.setDataPollingEnabled(true)` (PadScreen
  pauses the poll while a button is held so the `E/I/B` burst never interrupts
  a movement — same pattern as CalibrationScreen).

## Related pickers

- Mouths button → [SCREEN_MOUTH.md](SCREEN_MOUTH.md)
- Animations button → [SCREEN_GESTURE.md](SCREEN_GESTURE.md)
- Sounds button → [SCREEN_SOUNDS.md](SCREEN_SOUNDS.md)