# Language selector (SplashScreen): causes and fixes

**Status: resolved** (commits `b940a7f` and `5682d44`, 27-Nov-2026). Only
publication in 0.9.7 remains.

## Contents

- [Symptoms](#symptoms)
- [Causes](#causes)
- [Fixes](#fixes)
- [Verification](#verification)
- [How to reproduce similar problems without interacting with the desktop](#how-to-reproduce-similar-problems-without-interacting-with-the-desktop)
- [Files](#files)

## Symptoms
On LliureX 25 (Ubuntu Noble, Plasma 6.3.5 on Wayland, KDE neon's Qt 6.9.0), the
language selector in `src/views/screens/SplashScreen.qml`:
- displayed only the selected language in black;
- did not display the other languages when opened;
- displayed each row in black when highlighted by keyboard navigation.

This did not happen on LliureX 23 (Jammy) or in the development environment
(Qt 6.5.2, X11).

## Causes

### 1. Initial hypothesis (ruled out as the main cause): `monospace` font
The selector used `font.family: "monospace"`. On LliureX the monospace font is
Hack, which may not cover accents or Cyrillic well. This was a real but secondary
problem: it does not explain why only one row was visible.

### 2. Actual cause: the dropdown's `ListView` does not lay out its rows on Qt 6.9
The dropdown used the usual pattern (`popup.contentItem: ListView` with
`model: langCombo.delegateModel`). With Qt 6.9 all five rows are created, but
**all remain at `y=0`**, on top of one another. `ListView` gives the current row
`z=1`, so only that row (the highlighted one) is visible. This is why the
keyboard "revealed" each language.

Variants of a minimal QML example run with `qml6` on the machine ruled out the
Plasma palette, clipping (`clip`), the renderer (`QT_QUICK_BACKEND=software`),
fixed popup height, `required property` in the delegate, row `z`, binding the
model only on opening, and calling `forceLayout()` on opening. Only replacing the
`ListView` worked.

### 3. Why LliureX tests "stayed the same": stale QML cache
Several builds with the **same version number (0.9.6)** were installed. The
package binaries always have the same date (the changelog date, for reproducible
builds), and Qt validates `~/.cache/ZowiDesktop/ZowiDesktop/qmlcache` against that
date, so it kept running the old QML. The new QML appeared with an empty cache.
With a new version (0.9.7), the cache invalidates itself.

To test builds of the same version: `rm -rf ~/.cache/ZowiDesktop`
(or `XDG_CACHE_HOME=/tmp/cache-limpia ZowiDesktop`).

### 4. Separately: ~25 s startup without a window when Bluetooth is unavailable
This is unrelated to the selector but came up in the same session. The
`QtBluetoothBackend` constructor created a `QBluetoothLocalDevice`, which
queries BlueZ synchronously over D-Bus; without BlueZ running, it waited for the
D-Bus timeout (~25 s) on the GUI thread before creating the window.

## Fixes
- **Selector** (`SplashScreen.qml`): replace the `ListView` with a `Column` +
  `Repeater` inside the `Popup`. Hover, click and keyboard (↑ ↓ Enter Space) are
  implemented manually (`navIndex`, `commit()`). Upward opening and the border
  remain. The `ComboBox` and `Popup` palettes are set to app colors as a
  precaution (they do not depend on the Plasma theme).
- **Font**: Noto Sans (OFL 1.1), `NotoSans-Regular.ttf` and `NotoSans-Bold.ttf`
  in `fonts/` with `OFL.txt`. `fonts.qrc` is generated with
  `zowi_generate_qrc` in `src/gui/CMakeLists.txt`. It is loaded in
  `src/gui/main.cpp` and `src/gui/preview_main.cpp` using
  `QFontDatabase::addApplicationFont` and `app.setFont("Noto Sans")`.
  Removed `font.family: "monospace"` from `SplashScreen`, `WelcomeScreen`,
  `ScanScreen` and `ScreenTemplate`; it remains in `DevOverlay` and in the bit
  pattern in `MouthEditorScreen`.
- **Bluetooth** (`qt_bluetooth_backend.{h,cpp}`): `QBluetoothLocalDevice` is now
  a `std::unique_ptr` created on demand in `localDevice()`, only for `unpair()`.
- **CHANGELOG**: two entries under *Fixed* in `[Unreleased]`.

## Verification
- With an empty cache, all five rows and their highlights appeared on LliureX 25
  (Qt 6.9.0, Wayland), and choosing "Français" programmatically changed the selector.
- The actual keyboard and mouse were not tested on that machine (there was no
  way to inject input over `ssh`): a manual test is advisable.
- The no-Bluetooth case was not reproduced (the machine's adapter was active).

## How to reproduce similar problems without interacting with the desktop
`qml6` is installed on LliureX 25. Minimal QML with a `Timer` calling
`langCombo.popup.open()` and a screenshot with `spectacle -b -n -f` avoids the
need for clicks. Note: `spectacle -a` captures the active window, which may
belong to another application, and `pkill -f` from an `ssh` session matches its
own command line.

## Files
- `src/views/screens/SplashScreen.qml`
- `src/gui/main.cpp`, `src/gui/preview_main.cpp`, `src/gui/CMakeLists.txt`
- `fonts/` (`NotoSans-Regular.ttf`, `NotoSans-Bold.ttf`, `OFL.txt`)
- `src/backends/bt_qt/qt_bluetooth_backend.{h,cpp}`
