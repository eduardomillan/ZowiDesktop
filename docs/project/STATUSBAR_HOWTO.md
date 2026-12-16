# STATUSBAR_HOWTO.md — The status bar

> How the top status bar works: the Zowi face from the original Android app, the
> robot's name and state, and chips for battery, MAC, transport and firmware.
> It was designed in a proposal + proof of concept and then implemented; this
> document records the design decisions.

## Table of contents

- [Files](#files)
- [What it shows](#what-it-shows)
- [States](#states)
- [Chips](#chips)
- [Responsive behaviour](#responsive-behaviour)
- [Detail panel](#detail-panel)
- [Original iconography](#original-iconography)
- [Decisions](#decisions)
- [Previewing and testing](#previewing-and-testing)
- [i18n](#i18n)

## Files

| File | Role |
|---|---|
| `src/views/components/StatusBarView.qml` | Pure presentation. Takes plain properties (`connected`, `connecting`, `demo`, `transportLost`, `hasSaved`, `name`, `mac`, `battery`, `lowBatteryThreshold`, `transport`, `appId`) and draws everything. Knows nothing about `Robot` or `Session`. |
| `src/views/components/StatusBar.qml` | Thin adapter: binds `Robot` and `Session` onto `StatusBarView` and handles connect / reconnect / disconnect (with confirmation). This is what `ScreenTemplate` and `HomeScreen` instantiate. |
| `src/views/components/ConfigKeysDialog.qml` | The keys of the system or user config file (Ctrl+Alt+click on 🖥️ / 👤), opened by `StatusBar.qml`. |
| `src/views/screens/StatusBarPreviewScreen.qml` | Dev preview that drives `StatusBarView` with every state and several widths. |
| `images/android/zowi_{connected,low_battery,altered,disconnected}_icon.png` | The original faces. |

The bar height is the `status_bar_height` key of `config.json` (default **64**,
clamped to 36–96; see [CONFIG_HOWTO.md](CONFIG_HOWTO.md)). `ScreenTemplate` reserves
`statusBar.barHeight` and anchors the rest of the screen under it. Everything inside is
drawn for 48 px and scaled by `height / 48` (face, fonts, label heights, battery icon,
spacing), so the contents follow the height and always spans the full window width. Screens with
`showStatusBar: false` (Scan, Wizard, WizardFound) are unaffected.

## What it shows

- **Face** (32 px): the main indicator of the state.
- **Name** (bold) and **state in words** next to it, so the state never depends
  on colour alone. The name is the registered Zowi's name, or "Zowi" when unknown.
- **Chips** right after the text (see below).
- The whole group (face, name + state, chips) is **centred** in the bar, so the
  pieces stay close together instead of being pushed to both edges.
- The bar background keeps the existing palette (`color_bg_*`).

## States

| Situation | Face | Background | State text |
|---|---|---|---|
| Connected, base firmware | connected (teal, smiling) | `color_bg_connected` | Connected |
| Connected, battery low | low_battery (red, sad) | `color_bg_low_battery` | Low battery! |
| Connected, firmware not the base one | altered (orange, flat mouth) | orange (`color_bg_disconnected`) | Reprogrammed |
| Connecting | disconnected + pulsing blue ring | `color_bg_connecting` | Connecting… |
| Disconnected, saved Zowi | disconnected (grey, sad) | neutral grey | Zowi unavailable |
| No registered Zowi | disconnected | neutral grey | Not connected |
| Transport lost | disconnected + red ring | `color_bg_low_battery` | Zowi unavailable (USB/Bluetooth) |
| Other robot on USB | disconnected, red text | `color_bg_low_battery` | Other robot on USB (a different Zowi than the registered one answered; until unplugged) |
| Demo | green **outline** face, drawn in code (no fill) | none (transparent) | Demo mode |

- *Low battery wins over altered* for the face, as it is the safety-relevant one;
  the firmware chip still shows the difference.
- *Altered* means `Robot.appId` is known and differs from `ZOWI_BASE_v2` (the same
  rule `SettingsScreen` uses for the base firmware).
- Low battery is `battery < low_battery_threshold` (the same rule as
  `Robot.batteryLow`).
- While the battery is low, hovering the battery chip shows when it got low (`HH:mm`,
  from `Robot.lowBatteryDetected`, kept by `StatusBar.qml` as `lowBatteryTime`). The
  time is the last warning of this session; it is not stored between runs.
- Orange is used **only** for "altered"; disconnected states are grey.
- The demo face is drawn with a `Canvas` (coordinates of the 224 px original), so it
  stays sharp at any size and needs no image.

## The face is the connect button

The Zowi face on the left shows the state (connected, disconnected, low battery, altered firmware, demo) and is also the
**Connect / Reconnect / Disconnect button**: it shrinks a little while pressed. Connected → asks "Do you want to
disconnect Zowi?" (`ConfirmOverlay` in `StatusBar.qml`; not available during a firmware install) and then disconnects.
Not connected with a saved Zowi → connects (`face_click_connect` in `Standby`, `face_click_reconnect` otherwise).
While connecting, in demo mode, with the transport lost or with no saved Zowi it is not a button and a click opens the
detail panel as anywhere else on the bar. The old 🔗 / broken-chain chip and the text button were removed (redundant).

## Chips

In this order, each shown only when it has data:

0. **Factory reset** — small round chip with 🤖 (tooltip `factory_reset_tooltip`), right after the Connect/Disconnect button. Shown after Settings > Reset Zowi (session key `activeZowiReset`) or while the connected robot is named `$`; cleared when the robot starts again (name `#`) or is renamed, and by forgetting Zowi.
0. **Connect at start-up** — small round chip with 🔌 (tooltip `startup_connect_tooltip`), after the keyboard-control and game-controller chips. Shown while `Robot.startupConnect` is on (Settings option); hidden when off.
0. **Keyboard control** — small round chip with ⌨️ (tooltip `keyboard_control_tooltip`), right after the factory-reset chip. Shown while the Settings option "Control with the keyboard from any screen" is on (session key `keyboardGlobalControl`, default `keyboard_global_control`).
0. **Game controller** — small round chip with 🎮, right after the keyboard chip (or in its place when the keyboard one is not shown). Shown while a game controller is plugged in (`Gamepad.connected`, TN26; never without SDL2 or with `gamepad_enabled` off). Tooltip `gamepad_tooltip` ("Game controller connected") or, while the Settings option "Control with a game controller from any screen" is on (session key `gamepadGlobalControl`, default `gamepad_global_control`), `gamepad_tooltip_global` ("… move Zowi from any screen"); the controller's name goes on a second line. See [GAMEPAD_HOWTO.md](GAMEPAD_HOWTO.md).
1. **Battery** — filled chip: green, or red when low. Icon drawn in code (no
   original bitmap exists) plus the percentage, in white.
2. **Transport** — `BT`: yellow text on blue. `USB`: brown text on yellow.
3. **Firmware** — the `appId`; highlighted in orange with a thicker border when it
   is not the base firmware.
4. **MAC** — blue bold text, blue border. Always visible while known (the saved
   address is kept while disconnected). Ten quick clicks on it (each within 1.5 s of
   the previous one; a hint appears at the seventh, when three are left) open the administration
   shortcuts panel, only when `achievements_allow_shortcuts` is on (TN22). The clicks
   still reach the bar, so the detail panel opens as before. When the shortcuts are
   off, the seventh click shows instead "Shortcuts are off on this computer", saying
   whether the system file or the factory value decides it, and nothing opens (TN25). Over USB the chip shows the serial port name (for example `/dev/ttyACM0` or `COM3`) instead of an address; the shortcut works the same.
5. *(There is no Connect / Disconnect button: the face on the left does that job, see below.)*

6. **Player** — current ranking player and its total score: teal-green chip (`color_chip_player`, `#2f6f5e`), the player
   ("Player-971") in white and the score ("175") bigger, in bright orange. Shown whether or not a Zowi is connected, after the
   robot chips. Hidden when the ranking is off (`ranking_enabled`), there is no player yet
   or `status_bar_show_player` is `false` (default `true`). It refreshes when the ranking changes.

7. **Configuration layers** — one small round chip per optional configuration file found,
   lowest priority, shown whether or not a Zowi is connected (see
   [CONFIG_HOWTO.md](CONFIG_HOWTO.md)):
   - 🖥️ — the **system** file exists (`/etc/ZowiDesktop/config.json`, or
     `%PROGRAMDATA%\ZowiDesktop\config.json` on Windows).
   - 👤 — the **user** file exists (`~/.config/ZowiDesktop/config.json`, or the Windows
     equivalent). It is shown dimmed when the system does not allow user files
     (`allow_user_config` is not `true`): the file exists but is being ignored.

   Hovering a chip shows a short tooltip (no file paths: that is technical information).
   **Ctrl+Alt+click** on a chip (for administrators; a plain click opens the detail
   panel, as on the rest of the bar) opens a window (`ConfigKeysDialog.qml`) with the
   file path and every key the file defines, `key = value`, sorted by key and read from
   the file again at that moment. Each key says what became of it:
   - in effect: bold, no note;
   - *Another layer (environment or system) sets it* (user file only): a higher layer
     wins;
   - *No effect* (struck out): the user file is not allowed (a warning on top says
     so), an `allow_*` switch in the user file (read only from the system file), or a
     value that is not text, a number or a boolean;
   - *Unknown key: is it well written?* (orange): the key is not in the compiled
     `config.json`, probably a typo.

   The list shows the file as it is now, but the app keeps the values it read at
   start-up until it restarts. Data: `Config.fileEntries("system"|"user")` and
   `Config.filePath(...)`, backed by `ConfigStore::fileEntries()` in core (test
   `test_file_entries`). Escape or **Close** shuts it. A file counts when it opens and
   holds a JSON object; the state is read once at start (the layers are applied at start
   too, so a change needs a restart). The emoticons are drawn by the system emoji font.
   They come from the `Config` object (`systemConfigFound`, `userConfigFound`,
   `userConfigActive`), backed by
   `ConfigStore::layerStatus()` in core.

Battery, transport and firmware only appear while connected.

## Responsive behaviour

The group is centred horizontally and its parts are vertically centred. When the
whole group does not fit in the window width (minus a 12 px margin on each side),
chips are kept by priority — battery, MAC, transport, firmware, player, system config, user config — and the first one that
does not fit hides itself **and every lower-priority one** (so no lonely chip is
left). In the narrowest case only the face, the name and the state remain.

## Detail panel

A click anywhere on the bar opens an **in-window popup** (not a window-type popup,
because of Wayland), placed right under the bar and **centred horizontally** on it with the state, MAC, transport, firmware (marking whether it is
the base one) and battery with its warning threshold. The panel also has a *Reconnect* button when a Zowi is saved and the robot is not connected.

**Administration (TN25).** Under a thin line, in small text and the secondary colour,
a 🔒 *Administration* block lists the administration locks in effect, each with its
origin (*set by the system* when the system file decides it, *factory setting* when it
is the compiled value). It only appears when there is at least one, so a child does not
notice it, while a teacher who opens the panel can tell why a shortcut or an option does
nothing. The list comes from `Config.adminLocks` (core: `zowi::ConfigStore::adminLocks()`):

| Lock | Shown when |
|---|---|
| Shortcuts: off | `achievements_allow_shortcuts` is `false` (always, since the effect cannot be seen) |
| Your own settings: not used | the user file exists but `allow_user_config` is `false` |
| Environment variables: not used | some `ZOWI_*` variable is ignored because `allow_environment_config` is `false` |
| Connect at start-up: fixed | the system file defines `startup_connect` (the Settings option is locked) |

## Original iconography

The Android app had five round Zowi faces (kept in `docs/images/android/`):

| Original state | File | Used for |
|---|---|---|
| Connected | `zowi_connected_icon.png` | Connected |
| Low battery | `zowi_low_battery_icon.png` | Battery below the threshold |
| Altered | `zowi_altered_icon.png` | Non-base firmware |
| Disconnected | `zowi_disconnected_icon.png` | Disconnected, connecting, transport lost, not registered |
| Demo | `zowi_demo_icon.png` | **Not used**: the demo face is the green outline drawn in code |

The shipped PNGs in `images/android/` are RGBA (the originals were palette PNGs and
looked noisy when scaled down to 32 px). There is no original icon for battery,
Bluetooth, USB or firmware.

## Decisions

1. **Altered (orange)** = connected with a firmware that is not the base one.
2. **MAC** is always visible in the bar (not hidden behind the detail panel).
3. **Demo** has no background and an outline face in green, instead of grey/red.
4. **Disconnected** uses a neutral grey background so orange only means "altered".
5. **Chip colours:** BT yellow-on-blue, USB brown-on-yellow, MAC blue bold,
   battery green / red.
6. **Centred group:** face, text and chips are centred together (not split left/right).
7. **Narrow windows:** chips hide from the right until only face, name and state
   are left.
8. **Full width:** the bar background always stretches across the whole window.

## Previewing and testing

```bash
./src/views/tests/preview-statusbar.sh
```

`StatusBarPreviewScreen` has one button per state, width presets (*Auto* follows the
real window, so it can be resized freely) and a battery slider. Clicking the bar
opens the detail panel. For headless captures `--step N` selects the state with
`N % 100` and the simulated width with `N / 100`; see `src/views/tests/README.md`.

The preview app's `Robot`/`Session` mocks (`src/gui/preview_main.cpp`) expose the
subset the bar needs (`situation`, `battery`, `appId`, `activeTransport`,
`loadActiveZowiTransport`…), so every screen that has a status bar previews without
QML errors.

## i18n

Context `StatusBar.qml` (kept for both QML files). Keys: `connected`,
`status_connecting`, `status_unavailable`, `not_connected`, `status_low_battery`,
`status_demo` ("Demo mode"), `status_custom_firmware`, `status_transport_lost`,
`status_reconnect`, `via_bluetooth`, `via_usb`, `detail_mac`, `detail_transport`,
`detail_firmware`, `detail_firmware_base`, `detail_firmware_custom`,
`detail_battery`, `detail_battery_value`. The `BT`/`USB` chip labels, the firmware
`appId` and the MAC are not translated. The five locale files carry the same keys.
