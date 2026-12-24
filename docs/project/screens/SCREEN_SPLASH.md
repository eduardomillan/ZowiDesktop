# SCREEN_SPLASH — SplashScreen.qml

> Initial launch screen: Zowi image/title, a Continue pill with Quit as a text link, a row of round
> language flags (ES/CA/VA/EN/FR/BG/DE/IT/PT/RU), a "no connection available" banner when neither
> Bluetooth nor USB is present, and a dev-only "reset" (forget Zowi) button.

- **File:** `src/views/screens/SplashScreen.qml`
- **i18n context:** `"SplashScreen.qml"`
- **Initial item** of the `StackView` in `main.qml`. It is also reached from
  **Settings → Language** (the whole stack is replaced with it); picking a language
  there and pressing Continue goes back to Home.

## Índice

- [Signals](#signals)
- [QML context used](#qml-context-used)
- [Commands sent](#commands-sent)
- [Layout and resizing](#layout-and-resizing)
- [Logo animations](#logo-animations)
- [Implementation notes](#implementation-notes)

## Signals

| Signal | Emitted by | Consumed in |
|--------|-----------|-------------|
| `splashFinished()` | Continue button | `main.qml`: replace→ Home (wizard dismissed or device registered) or Welcome |
| `quitRequested()` | Quit button | `main.qml`: `Qt.quit()` |

## QML context used

- `Robot`: `bluetoothAvailable`, `usbAvailable`, `deviceAddress`.
- `Session`: `loadActiveZowiDeviceAddress()`, `saveString("locale", loc)`.
- `Translator`: `currentLocale()`, `load(loc)`.
- `Config.get(...)`: `splash_image`, `button_quit_visible` and theme colors;
  `Config.devMode`, `Config.devOverlayVisible` (dev reset button).
- `ForgetController` (`ForgetController.qml`) + `MessageBar` for the dev reset.

## Commands sent

- None directly. The dev reset uses `ForgetController`: it forgets only the Zowi saved in the
  session (with none, it says so) and sends `R #` only if that Zowi is connected right now.

## Layout and resizing

Three levels in one `ColumnLayout`: **top** (the group, slightly above the centre) the Zowi
image, "ZOWI" (the registered robot's name instead, when `activeZowiDeviceAddress` and
`activeZowiName` are both in the session; shrunk to fit), "Desktop", the Continue pill and
the Quit link; a flexible gap; **bottom** the "no connection" notice (when needed) and the
row of language flags. The notice no longer pushes the robot, because it sits in the bottom
part. The previous layout is kept as `.local/backups/SplashScreen.qml.bak`.

- **Image:** the only elastic piece; it is big (up to `unit × 0.44`, 264 px at
  1024×600) and shrinks first when the window is short (minimum 40 px). It is loaded
  at its source size (960×960), so it stays sharp with fractional scaling.
- **Continue / Quit:** Continue is the only filled accent pill (a bit wider than before).
  Quit (only if `button_quit_visible`) is a quiet text link under it, underlined on hover.
- **Language:** a row of ten **round flags**, in the same order as ZowiAppReborn plus Catalan (the senyera) before Valencian (the senyera with the blue band) (diameter `splash_flag_size`, 60 px at a 600 px window, scaled with the window, and capped so that the whole row, gaps and the bigger selected flag included, fits the window width: `(width − 2·margin − (n−1)·flagSpacing) / (n + 0.5)`) (no names; the name is a tooltip and the
  accessible name). The current one has an accent ring and is a little bigger; the others
  are dimmed and light up on hover. Flags are drawn in code by `FlagIcon.qml`.
- **Scale:** `unit = min(width, height)`; title `clamp(unit × 0.06, 26, 64)`
  (36 px at 600), tagline `clamp(unit × 0.027, 13, 24)`, gaps, margins and pills
  scale between sane limits.
- **Wayland (LliureX/KDE):** everything is in logical pixels and there is **no
  popup** (the language selector is always visible), so nothing depends on window
  positions. Compositors ignore client-side window `x`/`y`, so `main.qml` only uses
  them as a hint. `main.qml` also sets `minimumWidth: 480` / `minimumHeight: 360`
  (honoured on Wayland) and sizes the window from the screen it is on
  (`Screen.width/height` × `window_size_ratio`, default 0.75) instead of the whole
  virtual desktop.
- `screenName: "SplashScreen"` lives on the root item (the window title in
  `main.qml` reads it).
- Enter / Return also continues.

## Logo animations

The Zowi image plays one short animation 1 s after the screen opens and again on each click
(clicks are ignored for `splash_anim_cooldown` ms). There are **15**, picked from a shuffled bag
(all of them play before any repeats, never the same one twice in a row). While the cool-down lasts
the cursor over the robot is an arrow, and when it ends the robot flashes (a quick pop and a soft
halo behind it) to say it can be clicked again. The full list, how they are built, the keys
(`splash_anim_enabled`, `splash_anim_delay`, `splash_anim_cooldown`) and how to add one are in
[ANIMATIONS.md](../ANIMATIONS.md#splash-logo-animation).

## Implementation notes

- **No window reload on a language change.** `main.cpp` used to reload the whole QML
  on `languageChanged`, which destroyed and recreated the window. That reload is gone:
  the Splash (`_rev` read by `tr()`) and `AchievementUnlockDialog` (created once with
  `main.qml`) re-evaluate their texts in place, and any screen created later already
  reads the new language. The language is only changed here, so nothing else is alive
  with stale texts. If another place ever changes the language, its screens must do
  the same (or call for a reload). Debug builds still hot-reload on QML file changes.
- The language pills show the current locale (`Translator.currentLocale()`, kept
  in sync through `languageChanged`) and persist the choice via
  `Session.saveString("locale", ...)`. They replaced the old `ComboBox` + popup, which
  needed a `Column` + `Repeater` workaround on Qt 6.9 (LliureX 25) and pinned palette
  roles to dodge the KDE platform theme.
- The whole app uses the bundled **Noto Sans** (`fonts/`, loaded in `main.cpp`), so
  Català / Valencià / Français / Български / Deutsch / Português / Русский render the same on every system.
- `Component.onCompleted: splashScope.forceActiveFocus()`.
- A notice warns when no transport is available
  (`noticeVisible` = `!Robot.bluetoothAvailable && !Robot.usbAvailable`; a property so
  previews can force it).
- Dev reset only accessible when `Config.devMode && Config.devOverlayVisible`
  (overlay with a high `z`).
