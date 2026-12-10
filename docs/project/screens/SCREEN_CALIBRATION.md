# SCREEN_CALIBRATION — CalibrationScreen.qml

> Interactive servo-trim calibration: a 4-step pager (WARNING → LEGS → FEET →
> CHECK) mirroring the Zowi Android app's `CalibrationViewActivity`. All state
> lives in the C++ `CalibrationSession` core module, exposed to QML as
> `Calibration`.

- **File:** `src/views/screens/CalibrationScreen.qml`
- **i18n context:** `"CalibrationScreen.qml"`
- Pushed by `SettingsScreen.calibrationRequested` (and, since v0.7.4, by the
  Gravity project's action button — `action_target: "calibration"` in
  `projects/gravity/project.json`). Shows the Gravity project detail image
  (`qrc:/images/projects/gravity_thumb.png`) below the title when opened from a
  project, with its width parametrizable via `projectImageWidth`.

## Signals

- `calibrated()`: the trims were saved (the window shows the celebration screen). Never emitted if the robot dropped.
- `saving()`: "Confirm" was pressed (the window shows the wait cursor).
- `robotLost()`: the robot disconnected during the calibration (the window drops the wait cursor).
- `robotReturned()`: the robot reconnected while the screen was still locked (the window shows a message-bar notice, `main.qml` key `calibration_robot_back`).
- Navigation uses `ScreenTemplate`'s `backClicked`.

## QML context used

- `Calibration` (`CalibrationSessionController`): `adjust(index, delta)`,
  `sendServos()`, `resetToNeutral()`, `trimsCommand()`, `jumpToStep(s)`,
  `step`, `trimYL`/`trimYR`/`trimRL`/`trimRR`.
- `Robot`: `connected`, `sendData(cmd)`, `setDataPollingEnabled(false/true)`.
- `Config.get(...)`: theme colors.
- Optional `PreviewStep` variable (from `zowi_screen_preview --step N`).

## Commands sent

| UI action | Builder | Wire command |
|-----------|---------|--------------|
| Live trim move | `Calibration.sendServos()` | `G <yl> <yr> <rl> <rr>\r` (core keeps one `G` in flight) |
| Start / restart | `Calibration.reset()` | `C 0 0 0 0\r`: zeroes the trims stored in the robot (the firmware adds them to every `G`, so old ones would shift the pose seen while calibrating). Then `G 90 90 90 90\r` moves the robot to the neutral pose (visible jump on "Continue"). Cancelling afterwards leaves the robot with zero trims |
| Save trims | `Calibration.trimsCommand()` | `C <yl> <yr> <rl> <rr>\r` (persists to EEPROM) |
| Leave without saving | `Calibration.resetToNeutral()` | `S` (parks the servos). Trims already saved by a test stay on the robot; the firmware cannot read them back |
| After save | literal | 800 ms after `C`: `S\r` (park with the new trims; `C` itself homes with the old ones), then, on "Test", `H 12\r` (VICTORY gesture). On "Confirm" the screen emits `calibrated()` and `main.qml` replaces it with [CalibratedScreen](SCREEN_CALIBRATED.md), which plays a random happy gesture |

## Implementation notes

- `sendTimer` (200 ms) re-flushes the servos when the core debounce coalesces a
  quick adjustment (mirrors the CLI `needSend` loop).
- `Component.onCompleted`: fresh `Calibration.reset()` (or
  `jumpToStep(PreviewStep)`), disables data polling
  (`setDataPollingEnabled(false)`) to keep the channel clean; re-enabled on
  destruction.
- The trim columns reuse the `CalibrationTrimColumn` component
  (`src/views/components/CalibrationTrimColumn.qml`: ±1 fine, ±10 coarse).
- Trims are clamped to **±30°** by the core `CalibrationSession`.
- CLI counterpart: `zowi_cli calibrate` (interactive wizard or
  `--yl/--yr/--rl/--rr` direct mode).

## Why calibration starts from zero (and the jump on "Continue")

- The firmware adds its stored trims to every `G` position (`servo.write(pos + trim)`).
  If the old trims stayed in the robot, the pose seen while calibrating would be
  `90 + new + old`, and after saving the robot would end up in a different pose.
  Same as the Android app, calibration therefore zeroes the trims in the robot first.
- The firmware has no command to read the stored trims, so the app cannot start from the
  robot's current calibration, restore it on cancel, or avoid the jump to the
  uncalibrated neutral pose (90°) when the user presses "Continue". Remembering the last
  trims saved by the app was considered and discarded (stale when the robot is
  calibrated from another app or computer).
- The WARNING step shows this in red (`warning_neutral` in dark orange, `warning_vibration` in red) so the user is not surprised: the robot jumps to the neutral pose and the motors buzz slightly while they are powered during calibration. Servos stay powered until the user saves or cancels; they are not released on idle because that would misreport the robot's state.
- `C` makes the firmware home the servos with the old trims before storing the new ones,
  so after saving the app waits 800 ms and sends `S` to leave the robot in the new pose.
- Pending: a firmware command to read the trims (planned for the new firmware); see
  `.local/TODO.md`.
- The LEGS step shows `legs_mount_tip` (orange): if a leg looks very crooked at the 90° neutral pose, switch the robot off, refit the leg one spline notch over and start again; never turn a servo by hand while powered. Trims are for fine adjustment only.
- The top back button goes one step back (CHECK → FEET → LEGS) keeping the trims already set; from LEGS or WARNING it leaves the screen (sending `S`). It uses `ScreenTemplate.interceptBack` / `backIntercepted`.
- The FEET step shows `feet_tip` (explains in plain words what to look for and what the ±1 / ±10 buttons do).

## If the robot disconnects (TB16)

- When `Robot.connected` goes from true to false the screen sets `lost`: steps 1–3 and "Continue" are disabled and dimmed (`Config.dimOpacity`), `adjust`, `testMovement` and `confirmSave` do nothing, `sendTimer` and `afterSaveTimer` stop, and `robotLost()` is emitted. A red message (`robot_lost`) at the bottom says the only thing left is going back.
- Cancel and the back button stay active; with `lost`, back leaves directly (no step-by-step).
- It stays locked even if the robot reconnects by itself: what was adjusted no longer matches the robot, so the child must leave and start again (`robotReturned()` → message bar).
- If the link drops while saving, `afterSaveTimer` does nothing: the celebration screen and the "Equilibrista" achievement no longer fire for a save that never reached the robot.
- No lock if there was no robot from the start (demo mode): it only reacts to losing a connection.
