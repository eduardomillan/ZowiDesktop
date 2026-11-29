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
- The animation is picked from a shuffled bag: all six play before any repeats, and the same one never plays twice in a row.
- The screen plays it again each time it is opened (e.g. from Settings > Language).

**Animations** (each lasts 0.7-1 s and ends at the neutral values)

| Name | What it does | Uses |
|------|--------------|------|
| `jumpAnim` | Crouches, leaps, bounces on landing | `stretch.yScale`, `shift.y` |
| `wobbleAnim` | Damped side-to-side sway | `logo.rotation` |
| `pulseAnim` | Two quick heartbeat pulses | `logo.scale` |
| `spinAnim` | Full turn around the vertical axis, like a coin | `flip.angle` |
| `danceAnim` | Little hops left and right, leaning | `shift.x`, `shift.y`, `logo.rotation` |
| `surpriseAnim` | Stretches up, trembles, settles back | `stretch.yScale`, `shift.x` |

**Configuration** (see `CONFIG_HOWTO.md`)

| Key | Default | Meaning |
|-----|---------|---------|
| `splash_anim_enabled` | `true` | `false` turns the animation off |
| `splash_anim_delay` | `1000` | ms before the first animation |
| `splash_anim_cooldown` | `5000` | ms during which clicks are ignored; keep it above ~1000 (the longest animation) or a click could restart one that is still moving |

**How it is built**

- The `Image` sits inside an `Item` (`logo`) that keeps the layout role. Animations only touch its `rotation`/`scale` and its `transform` list (`stretch`, `flip`, `shift`), so the `ColumnLayout` never fights them.
- `playLogo()` is the only entry point (timer and click). It checks `animBusy`, starts the cooldown `Timer` and restarts the chosen animation.
- Every animation must start and end at the neutral values (`rotation` 0, `scale` 1, `stretch.yScale` 1, `flip.angle` 0, `shift` 0).

**Adding an animation:** write a new `SequentialAnimation` with those neutral start/end values, add it to the `list` in `playLogo()`, and raise the bag size in `_nextAnim()` (`[0, 1, 2, ...]`).
