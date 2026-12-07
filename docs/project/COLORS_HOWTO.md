# Colors — How To

> How the colors of the app are defined and used: every color is a `color_*` key of
> `config.json`, the screens read it through the `Theme` module, and a check keeps literal
> colors out of the QML. On top of it, color themes (Classic, Dark, High contrast) the user picks in Settings.

## Table of Contents

- [Rule](#rule)
- [The Theme module](#the-theme-module)
- [Colors by purpose](#colors-by-purpose)
- [What is not themable](#what-is-not-themable)
- [Adding or changing a color](#adding-or-changing-a-color)
- [The check](#the-check)
- [Color themes](#color-themes)

---

## Rule

**QML never carries a color of its own.** Every color the app draws is a `color_*` key of
`src/config.json`, documented in [CONFIG_HOWTO.md](CONFIG_HOWTO.md#colors), and the screens use it as
`Theme.<role>`. That way an installation can change any color with the usual layers (system file,
environment, user file) and, later, a theme can change them all at once.

Not allowed in a `.qml` file: `Config.get("color_...")` (use `Theme`), and a literal like `"#2d5a2d"`.
Allowed: `"transparent"`, and colors derived from a `Theme` one (`Qt.darker(Theme.surface, 1.08)`).

## The Theme module

`ThemeController` (`src/gui/controllers/ThemeController.*`) is a `QQmlPropertyMap` registered as `Theme`:

- One property per `color_*` key, with the prefix dropped and snake_case turned into camelCase:
  `color_primary` → `Theme.primary`, `color_bg_app` → `Theme.bgApp`, `color_text_on_warning` → `Theme.textOnWarning`.
- The values are those of the merged configuration (compiled `config.json`, then the system /
  environment / user layers). `config.json` is the **only** place with a default: the QML has no
  fallback values.
- The properties notify: a change of a color (`ThemeController::setColor` from C++, or applying a theme) repaints every open screen that uses
  `Theme.primary`. Color themes call it (see below); `test_theme` checks that a QML binding follows it.
- Values are text (`"#rrggbb"`), like `Config.get` returned, so they can still be used where a color is expected.
- A typo in a role (`Theme.primry`) gives `undefined` in QML without a warning: the check below catches it.

## Colors by purpose

The full list, with default values, is in [CONFIG_HOWTO.md](CONFIG_HOWTO.md#colors). By purpose:

| Purpose | Keys |
|---------|------|
| Main palette | `primary`, `primary_pressed`, `accent`, `accent_pressed`, `accent_dark`, `danger`, `danger_pressed`, `danger_strong`, `error`, `warning`, `warning_pressed`, `warning_text` |
| Backgrounds | `bg_app`, `bg_dialog`, `bg_soft`, `bg_hover`, `bg_pressed`, `bg_neutral`, `bg_danger_pressed`, `surface`, `neutral`, `scrim` |
| Status bar states | `bg_connecting`, `bg_connected`, `bg_disconnected`, `bg_low_battery`, `bg_notice`, `text_notice` (message bar notices), `bg_key_notice`, `text_key_notice` (the keyboard-control notice), `fg_connecting`, `fg_demo`, `firmware`, `chip_player`, `chip_score` |
| Text | `text`, `text_secondary`, `text_inverse`, `text_on_neutral`, `text_on_warning`, `text_warning` |
| Disabled controls and borders | `bg_disabled`, `fg_disabled`, `border_disabled`, `border` |
| Timeline chips | `chip_animation`, `chip_animation_dark`, `chip_mouth`, `chip_mouth_dark` (movements use `accent`) |
| Mouths Editor | `grid_bg`, `grid_border` |
| Decoration | `highlight` |

Confetti on the CALIBRATED screen is not a set of its own: it uses `danger`, `warning`, `warning_text`,
`accent`, `fg_connecting` and `primary`.

## What is not themable

- **Flags** (`FlagIcon.qml`): the colors of the countries must not follow a theme.
- **Developer-only screens**: `DevOverlay.qml`, `ScanConceptPreviewScreen.qml`, `StatusBarPreviewScreen.qml`.
- **Pictures** (the PNG images) and `transparent`.
- The one color of the preview tool's window (`zowi_screen_preview`).

These files are listed in `scripts/check_colors.py` as allowed to have literal colors.

## Adding or changing a color

1. Add the `color_<purpose>` key to `src/config.json` **in alphabetical order**.
2. Document it in `CONFIG_HOWTO.md` (the Colors table and the alphabetical index).
3. Use `Theme.<camelCase>` in the QML. Reuse an existing key when the purpose is the same: do not add a
   near-duplicate of a grey.
4. Run `python3 scripts/check_colors.py` (or `ctest -R check_colors`).

## The check

`scripts/check_colors.py` (also the CTest `check_colors`) fails when:

- a `Theme.<role>` used in `src/views` is not a `color_*` key of `config.json` (a typo);
- a `Config.get("color_...")` is left;
- a hexadecimal color literal is left in a `.qml` file outside the allowed ones.

`test_theme` checks the role names and that a QML binding follows `setColor`.

## Color themes

A theme is a named set of `color_*` values. They are files in `themes/<id>.json`, built into the
app (`themes.qrc` is generated like the others, so a new file only needs a rebuild):

```json
{ "colors": { "color_bg_app": "#121a14", "color_primary": "#8fd18f" } }
```

- Shipped themes: **`classic`** (no file content: the colors of `config.json`, the default),
  **`dark`**, **`high_contrast`** (black on white with strong borders; the contrast of its text
  pairs is at least 7:1) and three light colour themes, **`orange`**, **`blue`** and **`brown`**, that change the
  main palette (buttons, text, backgrounds, borders) and keep the meaning colors (red for danger, etc.).
  `test_theme` checks the contrast of the text pairs of all of them.
- A theme may define only some colors: the others keep the value of `config.json` (including any
  system / environment / user override). The dark and high contrast themes define all 48; the orange, blue and brown ones define about 20.
- The name shown in Settings is the translation `theme_<id>` in the `SettingsScreen.qml` context of
  every `i18n/zowi_*.json`: a new theme needs it in the five languages.
- **Choosing:** Settings → **Theme** opens a list with a sample of colors per theme; picking one applies it
  at once (no restart) and saves its id in the session (`theme`), so it is the same at the next start.
  An id that no longer exists falls back to `classic`.
- API: in QML the colors are `Theme.<role>`; the operations are `Themes.ids`, `Themes.current`,
  `Themes.apply(id)` (false if it does not exist) and `Themes.colors(id)` (for samples). They are a separate
  object (`ThemeSwitcher`) because QML does not see the methods of a property map.
- Not done yet: themes of the user (files in a data folder). The format is already the same.
- To try a theme without the GUI: `PREVIEW_THEME=dark zowi_screen_preview <screen.qml>`.

### Making a new theme

1. Copy `themes/dark.json` to `themes/<id>.json` and change the values.
2. Add `theme_<id>` to the five `i18n` files (context `SettingsScreen.qml`).
3. Rebuild and run `ctest -R test_theme` (valid colors, only existing keys, contrast of the shipped ones).
4. Look at it with `PREVIEW_THEME=<id>`: the PNG images (robot, icons) do not change with a theme,
   so a very dark theme must keep them readable.

## History

TM3 (0.12.0) moved about 480 colors of the QML into configuration. The default values did not change,
with a few exceptions where two almost identical greys or reds were merged into one key: the locked
and disabled texts (`#8a8a8a`, `#777777`, `#999999` → `fg_disabled`), the secondary text (`#555555` →
`text_secondary`), the pressed primary button of the calibration screen (`#1c3a1c` →
`primary_pressed`), the cancel button of the Timeline (`#d9534f` → `danger`), the hover of the scan
list (`#eaf5ea` → `bg_hover`), the start screen notice (`#fff4e5` → `bg_disconnected`), and the purple of
the confetti, which is gone.
