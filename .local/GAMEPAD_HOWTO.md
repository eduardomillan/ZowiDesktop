# Game controller settings screen — proposal

> Status: **proposal, waiting for decisions** (written 2026-12-19; tracked as TN28 in
> `.local/TODO.md`). Nothing is implemented. The controller itself works (TN26,
> released in 0.14.1, tried over USB and Bluetooth on Linux); what it does today is
> described in [`docs/project/GAMEPAD_HOWTO.md`](../docs/project/GAMEPAD_HOWTO.md).
> This file is about a **new screen to set up the controller**: which action each
> button fires, modifier buttons, joysticks, feedback (vibration, light, sound).
> When the decisions are taken: write them in [Decisions](#decisions), update TN28,
> add the item to `docs/project/PLANNING.md` (M14), and when it is built merge this
> into `docs/project/GAMEPAD_HOWTO.md` and delete this file.

## Table of contents

- [Before anything: does it clash with TN12?](#before-anything-does-it-clash-with-tn12)
- [What a controller offers](#what-a-controller-offers)
- [Questions to decide](#questions-to-decide)
- [Proposal in three phases](#proposal-in-three-phases)
- [Decisions](#decisions)

## Before anything: does it clash with TN12?

TN12 ("in-app configuration screen", postponed: too much effort for little benefit
today) is about editing the user and system `config.json` from the app. This screen
is much smaller: one feature (the controller) and one user preference (its map). It
does not edit `config.json`, so it should not contradict TN12. **To confirm.**

## What a controller offers

Read with SDL 2.0.20 (the version in LliureX 23 / jammy; noble has a newer one).

| Input | How many | Used today |
| --- | --- | --- |
| Buttons: A, B, X, Y, LB, RB, Back, Start, Guide, stick clicks, D-pad | 15 | 9 |
| Analog triggers (LT, RT) | 2 | speed down / up |
| Joysticks: 2 axes each, 4 or 8 directions | 2 | left one only, like the D-pad |
| Extras on some pads: 4 back paddles, Share/Capture (`MISC1`), touchpad click | up to 6 | no |
| Gyroscope and accelerometer (Switch Pro, PS4, PS5; SDL 2.0.14+) | — | no (tilt the pad to walk?) |
| Vibration (`SDL_GameControllerRumble`), light colour (`SDL_GameControllerSetLED`, PS4/PS5), pad type (`SDL_GameControllerGetType`: Xbox, PS, Switch) | — | no; the type lets the screen draw the right pad and button names |

Actions available today (tokens shared with the keyboard, `zowi/key_map.h`): walk
`up`/`down`, `turn_left`/`turn_right`, moonwalk `left`/`right`, `speed_up`/`speed_down`
and `move_<id>` (firmware moves 5..20). Not reachable from the controller yet:
gestures, mouths, Zowi's sounds and an explicit "stop".

## Questions to decide

Each question has a leaning (**→**); answer "yes" or correct it.

### 1. Who sets up the controller: the kid or the teacher?

If it is the kid, the screen must feel like a game ("press the button you want to
use to jump"); if it is the teacher, something more technical is enough. And if the
kid does it, can the school stop it, like the `allow_*` keys do?

→ The kid sets it up, and a system key `gamepad_remap_allowed` can lock it.

### 2. Several different controllers in a classroom: one map each, or one for all?

SDL gives each controller model an id (GUID), so a map per model is possible.

→ One shared map first; per-model profiles later (phase 3).

### 3. If A jumps and A+B does something else, when should Zowi jump after A is pressed?

This is the key question about combinations. If A+B exists, pressing A must wait
about 150 ms in case B arrives, so every action on A responds late.

The alternative with no wait is **modifiers**: holding LB changes what the other
buttons do, like the Shift key. With LB and RB as modifiers, the other 13 buttons
give 39 possible actions, and none of them waits.

→ Modifiers yes; simultaneous combinations (chords) no. To confirm: is that enough,
or are A+B-style combinations wanted too?

### 4. What should happen when the joystick is pushed only a little?

Today the stick works like the D-pad: it moves or it does not. It could go faster the
further it is pushed, using the speed parameter the moves already have.

The right joystick does nothing today. It could pick mouths or gestures with a
circular menu: tilt it towards a mouth and let go.

→ Left stick walks, with speed following the push (optional); right stick opens a
circular menu of gestures or mouths.

### 5. "Sound": on the robot or on the computer?

- Zowi's sounds (its buzzer) can be actions you can assign, like gestures and mouths.
- The computer can play a click when a button is pressed.
- The controller can answer too: vibrate (for example when a locked move is
  pressed), or change its light colour (PlayStation pads) with the robot's battery.

→ To decide: which of the three.

### 6. Press, hold, long press or double press?

As in question 3, long and double presses force a wait.

→ Press and hold (as today) for everything; long press only on buttons with no short
action, such as Start or Back.

### 7. Should the controller also move around the app (menus, Back, OK), or only drive the robot?

→ Only the robot in this work. Moving around the menus with the controller changes
every screen; it would be a separate item.

### 8. A move locked by an achievement and set on a button: does it stay locked?

→ Yes, with the padlock on the settings screen and a vibration when it is pressed.

## Proposal in three phases

### Phase 1 — core, no new screen yet

- A binding table in core (Qt-free, with tests): *layer (normal, with LB, with RB) +
  input → action*. Inputs: every button, both triggers, stick directions.
- Saved as JSON (a user file next to the session, or a session key: to decide). The
  default is exactly today's map, so nobody notices the change.
- New actions besides today's: gestures, mouths, Zowi's sounds and "stop".
- Conflict check: two actions on the same input and layer.
- Key `gamepad_remap_allowed` in `src/config.json` (alphabetical order) and in
  `CONFIG_HOWTO.md`.
- `zowi_cli gamepad map` shows the table.

### Phase 2 — the screen

- A drawing of the controller following its type: Xbox, PlayStation or Switch, with
  its own letters or symbols.
- Tabs "Normal", "With LB", "With RB".
- To assign: touch an action, then press the button on the controller ("Press the
  button you want!").
- Test mode: pressing a button lights it on the drawing and says what it does.
- "Back to the usual" button, with confirmation.
- Texts in the nine languages, for kids; colours from the theme; in-window popups.

### Phase 3 — extras

- Speed following how far the stick is pushed.
- Circular menu on the right stick.
- Vibration and controller light.
- Profiles per controller model.
- Tilt the controller to walk (gyroscope).
- Long press on Start and Back.

## Decisions

| # | Question | Decision |
| --- | --- | --- |
| 0 | Clash with TN12 | |
| 1 | Who sets it up; school lock | |
| 2 | One map or per model | |
| 3 | Modifiers / chords | |
| 4 | Analog stick, right stick | |
| 5 | Sound, vibration, light | |
| 6 | Press types | |
| 7 | Moving around the app | |
| 8 | Locked moves | |
