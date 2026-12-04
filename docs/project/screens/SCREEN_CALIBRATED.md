# SCREEN_CALIBRATED — CalibratedScreen.qml

> Celebration shown after a calibration is saved: Zowi (the image) plays a random
> animation, the robot plays a random happy gesture, confetti falls and a short
> text explains what happened. After `calibrated_close_delay` (default 5 s) (or a tap) it returns to the screen the
> calibration was opened from.

- **File:** `src/views/screens/CalibratedScreen.qml`
- **i18n context:** `"CalibratedScreen.qml"` (`title`, `text`)
- **Opened by:** `main.qml` (`pushCalibration()`), when `CalibrationScreen` emits
  `calibrated()` after saving. The calibration screen is replaced by this one, so
  closing it goes back to Settings or Home (wherever the calibration started).

## Signals

- `finished()`: emitted after `calibrated_close_delay` (default 5000 ms) or on a tap; `main.qml` pops the screen.

## Behaviour

- Robot: one random happy gesture (`H n`): Happy (1), Super Happy (2), Love (7), Victory (12). Only sent while a robot is connected. (The "Test" button of the
  calibration still plays Victory.)
- Image: the picture of the gesture the robot is playing (same `animation_*_button.png` as the gesture selector), with one random animation (jump, wobble, pulse, spin).
- Confetti: 80 coloured pieces spread over the whole width of the screen (parented to the screen, above the status bar). Each starts after a short random delay (up to 25 % of `calibrated_close_delay`), fades in at the top, falls with a slight drift to the bottom edge and fades out there. The pieces are created only once the screen has a size (otherwise they pile up in the top-left corner).
- No back button; a tap anywhere closes it early.
- Preview: `src/views/tests/preview-screen.sh CalibratedScreen --connected`.
- From the moment "Confirm" is pressed until the app is back on the previous screen, `main.qml` shows the wait cursor (`waitCursor`, a MouseArea that does not take buttons, so a tap still closes the celebration). `CalibrationScreen.saving()` starts it.
- The confetti timing is a fraction of `calibrated_close_delay` (delay up to 25 %, fall 55–75 %), so every piece has faded out by the time the screen closes, whatever the value.
