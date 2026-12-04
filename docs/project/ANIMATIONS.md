# Animation formats supported in QML

## Table of contents

- [Supported formats](#supported-formats)
- [Recommended approaches for SplashScreen](#recommended-approaches-for-splashscreen)
- [Splash logo animation](#splash-logo-animation)

## Supported formats

| Type | Format | How to use |
|------|--------|------------|
| **Animated GIF** | `.gif` | `AnimatedImage { source: "file.gif" }` — plays automatically |
| **Sprite sheet** | `.png`, `.jpg` (single strip with frames) | `SpriteSequence` / `AnimatedSprite` — ideal for character animations |
| **Individual frames** | `.png`, `.jpg` | `Timer` + switch `Image.source` (what `AnimatedZowi.qml` already does) |
| **SVG** | `.svg` | `Image { source: "file.svg" }` — scalable, no CSS animation |
| **Animated WEBP** | `.webp` | Limited support in Qt 5.15, better in Qt 6 |
| **Lottie / JSON** | `.json` | Requires external library (lottie-qml) |

## Recommended approaches for SplashScreen

- **Sprite sheet**: export your animation as a single PNG strip and use `AnimatedSprite`. Most efficient and clean.
- **Animated GIF**: simplest — just switch to `AnimatedImage` instead of `Image`, but limited quality.
- **Keep using `AnimatedZowi.qml`** (frame switching with `Timer`): works well and is already in place.

## Splash logo animation

The Zowi picture on `SplashScreen.qml` plays a short random animation. It uses none of the formats above: the picture is a single PNG, so the moves are made with QML transforms (no new assets).

**Behaviour**

- `splash_anim_delay` ms after the screen opens, one animation plays and the logo stops.
- Clicking the logo plays another one, but clicks are ignored for `splash_anim_cooldown` ms counted from the moment the last animation started (the first one counts too).
- The animation is picked from a shuffled bag: all fifteen play before any repeats, and the same one never plays twice in a row.
- The screen plays it again each time it is opened (e.g. from Settings > Language).

**Animations** (each lasts 0.7-1.4 s and ends at the neutral values)

| Name | What it does | Uses |
|------|--------------|------|
| `jumpAnim` | Crouches, leaps, bounces on landing | `stretch.yScale`, `shift.y` |
| `wobbleAnim` | Damped side-to-side sway | `logo.rotation` |
| `pulseAnim` | Two quick heartbeat pulses | `logo.scale` |
| `spinAnim` | Full turn around the vertical axis, like a coin | `flip.angle` |
| `danceAnim` | Little hops left and right, leaning | `shift.x`, `shift.y`, `logo.rotation` |
| `surpriseAnim` | Stretches up, trembles, settles back | `stretch.yScale`, `shift.x` |
| `nodAnim` | Bows twice, as if saying "yes" | `stretch.yScale` |
| `shakeNoAnim` | Quick side to side with a little tilt ("no") | `shift.x`, `logo.rotation` |
| `hopsAnim` | Three small hops, each lower than the last | `shift.y` |
| `blinkAnim` | Fades out and in twice | `logo.opacity` |
| `curiousAnim` | Tilts one way, holds, then the other | `logo.rotation`, `logo.scale` |
| `squashAnim` | Accordion: wide and short, then narrow and tall | `stretch.xScale`, `stretch.yScale` |
| `mirrorAnim` | Turns to show its back, pauses and turns back | `flip.angle` |
| `leapAnim` | Big leap while spinning all the way round | `stretch.yScale`, `shift.y`, `flip.angle` |
| `waddleAnim` | Rocks from foot to foot like a penguin | `logo.rotation`, `shift.x` |

**Configuration** (see `CONFIG_HOWTO.md`)

| Key | Default | Meaning |
|-----|---------|---------|
| `splash_anim_enabled` | `true` | `false` turns the animation off |
| `splash_anim_delay` | `1000` | ms before the first animation |
| `splash_anim_cooldown` | `3000` | ms during which clicks are ignored; keep it above ~1400 (the longest animation) or a click could restart one that is still moving, and the "ready" flash is skipped |

**How it is built**

- The `Image` sits inside an `Item` (`logo`) that keeps the layout role. Animations only touch its `rotation`/`scale` and its `transform` list (`stretch`, `flip`, `shift`), so the `ColumnLayout` never fights them.
- `playLogo()` is the only entry point (timer and click). It checks `animBusy`, starts the cooldown `Timer` and restarts the chosen animation.
- Every animation must start and end at the neutral values (`rotation` 0, `scale` 1, `opacity` 1, `stretch.xScale` and `stretch.yScale` 1, `flip.angle` 0, `shift` 0).
- **Cool-down feedback:** while the cool-down lasts the cursor over the logo is an arrow; when it ends the robot flashes (`readyFlash`: a pop to 1.09 and back, plus a halo of `color_accent` behind it that grows and fades in 0.5 s). It is skipped while an animation is still running, and a click during the flash stops it. There is no bar or counter on purpose.

**Adding an animation:** write a new `SequentialAnimation` with those neutral start/end values, add it to `_anims()` and raise `animCount` (the bag in `_nextAnim()` is built from it).
