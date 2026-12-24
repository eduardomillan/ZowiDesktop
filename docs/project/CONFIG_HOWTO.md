# Configuration — How To

> How Zowi Desktop is configured: the compiled `config.json`, the optional
> override layers (system file, environment variables, user file) and every key
> with what it does and its possible values.

## Table of Contents

- [How it works](#how-it-works)
  - [Layers and priority](#layers-and-priority)
  - [Where the files are](#where-the-files-are)
  - [Switches that enable the lower layers](#switches-that-enable-the-lower-layers)
  - [Environment variables](#environment-variables)
  - [Value formats](#value-formats)
  - [The Debian package](#the-debian-package)
- [Recipes](#recipes)
- [Keys](#keys)
  - [Configuration layers](#configuration-layers)
  - [Connection and robot](#connection-and-robot)
  - [Firmware restore](#firmware-restore)
  - [Logging and development](#logging-and-development)
  - [Ranking](#ranking)
  - [Achievements](#achievements)
  - [Window and messages](#window-and-messages)
  - [Help dialogs and games](#help-dialogs-and-games)
  - [Timeline](#timeline)
  - [Links and images](#links-and-images)
  - [Colors](#colors)
- [Keys in alphabetical order](#keys-in-alphabetical-order)

---

## How it works

`src/config.json` is **compiled into the app** (the GUI reads the Qt resource
`:/src/config.json`; the CLI reads the file `src/config.json` from the workspace)
and holds the default value of every key. So that one installation can behave
differently without recompiling, the app applies up to three **override layers**
on top of it, for both the GUI and `zowi_cli`.

**The GUI reads the configuration only when it starts.** After you change any
file or environment variable, close Zowi Desktop and open it again; the new
values are not applied to the running window. This includes the achievements
keys (`achievements_*`, such as the shortcuts switch), the battery threshold and
the ranking switches. `zowi_cli` reads the files on each run, so it needs no
restart.

### Layers and priority

From highest to lowest priority:

| # | Layer | Used when |
|---|-------|-----------|
| 1 | **System file** | always, if it exists |
| 2 | **Environment variables** `ZOWI_<KEY>` | `allow_environment_config` is `true` |
| 3 | **User file** | `allow_user_config` is `true` |
| 4 | **Compiled `config.json`** | always (the defaults) |

Each key is resolved on its own: **if a layer does not define a key, the value of
the next lower layer applies.** The system file wins over everything: a key set
there cannot be changed by the environment or the user. Only the administrator
edits it.

**Session choice for three keys.** `achievements_enabled`, `achievements_lock_content` and `projects_quiz_wait`
also accept a choice saved in the user's session by `zowi_cli achievements layer|locking` and
`zowi_cli projects quiz-wait` (see [ZOWI_CLI_HOWTO.md](ZOWI_CLI_HOWTO.md)). It sits between the user file and
the compiled value: system > environment > user file > **session choice** > compiled `config.json`. So it
only counts when no override layer defines the key. `default` in the command removes it.

| Session key (`ZowiApp.json`) | Values | Written by | Config key it fills in |
|------------------------------|--------|-----------|------------------------|
| `adminAchievementsEnabled` | `"true"` / `"false"` | `zowi_cli achievements layer on\|off` | `achievements_enabled` |
| `adminAchievementsLockContent` | `"true"` / `"false"` | `zowi_cli achievements locking on\|off` | `achievements_lock_content` |
| `adminQuizBlocking` | `"true"` / `"false"` | `zowi_cli projects quiz-wait on\|off` | `projects_quiz_wait` |

The app reads them at start-up and again whenever the session file is changed by another program such as `zowi_cli` (the rule is `zowi::resolveAdminSwitch`); a missing key means no choice. A switch made with a shortcut (`Ctrl+Shift+A/L/Q`) lasts until the app is closed or the file changes.

### Where the files are

| Layer | Linux | Windows |
|-------|-------|---------|
| System | `/etc/ZowiDesktop/config.json` | `%PROGRAMDATA%\ZowiDesktop\config.json` |
| User | `~/.config/ZowiDesktop/config.json` (or `$XDG_CONFIG_HOME/ZowiDesktop/config.json`) | `%APPDATA%\ZowiDesktop\config.json` |

The user file lives in the same folder as the session file `ZowiApp.json`.
The status bar shows an emoticon for each of these files that exists: 🖥️ for the system file and
👤 for the user file (dimmed when the user file is ignored because `allow_user_config` is not
`true`); hover it for a short explanation. **Ctrl+Alt+click** on one of them lists the keys
that file defines, with their values and whether each one is in effect, overridden by a
higher layer, without effect (user file not allowed, an `allow_*` switch in the user file)
or unknown (not a key of the compiled `config.json`: probably a typo). The list reads the
file again, but the app keeps the values it read at start-up until it restarts. See
[STATUSBAR_HOWTO.md](STATUSBAR_HOWTO.md#chips).
A file that does not exist, is not valid JSON or is not a JSON object is ignored
(with a warning on stderr). Files only need the keys they change.

### Switches that enable the lower layers

`allow_environment_config` and `allow_user_config` (and, for the achievements shortcuts, `achievements_allow_shortcuts`) are **`false` in the compiled
config**: the environment and the user file are ignored until the **system file**
turns them on. These two keys are read **only** from the system file (or the
compiled defaults); the user file and the environment cannot set them.

When one of these switches keeps something off, the status bar detail panel lists it
under a small 🔒 *Administration* block, with its origin (*set by the system* or
*factory setting*): the shortcuts always while they are off, the user file only when it
exists, and the environment only when some `ZOWI_*` variable is being ignored. The
achievements shortcuts also say that they are off when someone tries them. See
[STATUSBAR_HOWTO.md](STATUSBAR_HOWTO.md#detail-panel).

An installation without a system file therefore uses the compiled values only.
To lock a setting there are two ways: put that key in the system file (it can't be
changed from below), or leave both switches at `false`.

### Environment variables

`ZOWI_` followed by the key in upper case: `ranking_enabled` →
`ZOWI_RANKING_ENABLED`. An empty variable is ignored. Handy for a one-off run:

```bash
ZOWI_RANKING_ENABLED=false ./ZowiDesktop      # needs allow_environment_config=true in the system file
```

`DEV_MODE` (no prefix) is a separate, older switch that forces development mode
on or off for a run (`1`, `true`, `on`); it is not affected by the layers.

### Value formats

Values are text, as in `config.json`. Yes/no keys accept `true` / `false` or
`1` / `0`, in any case. In the system and user files you may also write a JSON
boolean (`true`) or number (`2000`); they are stored as text.

### The Debian package

The `.deb` installs `/etc/ZowiDesktop/config.json` as a **configuration file that
upgrades do not overwrite**, containing:

```json
{
    "dev_mode": "false",
    "log_level": "warn"
}
```

The administrator adds there the keys to change, for example `ranking_enabled`
or the two `allow_*` switches. The AppImage and the Windows builds do not
install a system file (create it by hand if needed).

## Recipes

Turn the ranking off on a school installation (nobody can turn it back on):

```json
{
    "ranking_enabled": "false"
}
```

Let users and the environment adjust settings, except the ranking:

```json
{
    "allow_user_config": "true",
    "allow_environment_config": "true",
    "ranking_enabled": "false"
}
```

Let a user choose their own start window size (system file allows it, user file
sets it):

```json
{ "allow_user_config": "true" }
```

```json
{ "window_size_ratio": "0.6" }
```

## Keys

Default values are the ones in `src/config.json`. "Read by" says who uses the key.

### Configuration layers

| Key | Default | Meaning and values |
|-----|---------|--------------------|
| <a id="allow_environment_config"></a>`allow_environment_config` | `false` | `true` / `false`. Lets `ZOWI_<KEY>` variables override keys. Only honoured in the system file or the compiled config. |
| <a id="allow_user_config"></a>`allow_user_config` | `false` | `true` / `false`. Lets the user file override keys. Only honoured in the system file or the compiled config. |

### Connection and robot

| Key | Default | Meaning and values |
|-----|---------|--------------------|
| <a id="transport"></a>`transport` | `auto` | Not read at the moment: the transport preference (`auto`, `bt`, `usb`) is stored in the session file. |
| <a id="usb_baud"></a>`usb_baud` | `115200` | Serial speed used to talk to the robot over USB. Integer. |
| <a id="usb_bootloader_baud"></a>`usb_bootloader_baud` | `115200` | Serial speed used when flashing over USB. Integer. |
| <a id="connect_timeout"></a>`connect_timeout` | `10000` | Milliseconds to wait for a connection before giving up. |
| <a id="startup_connect"></a>`startup_connect` | `false` | `true` makes the app connect to the registered Zowi by itself right after the start screen. `false` (default) leaves it unconnected: the status bar shows the registered Zowi (or that none is registered) with a **Connect** button. The user can also change it in Settings (**Connect to the robot at start-up**); that choice is saved in the session and wins over this key unless the **system** file `/etc/ZowiDesktop/config.json` defines it, in which case the Settings option is locked. The command line (`zowi_cli`) ignores it. |
| <a id="zowi_mac_prefix"></a>`zowi_mac_prefix` | `B4:9D:0B:3` | Start of the Bluetooth address of Zowi robots; the scan screen and `zowi_cli scan` use it to show only Zowis. |
| <a id="zowi_default_name"></a>`zowi_default_name` | `Zowi` | Name proposed for a robot and used as the factory name when forgetting one. A robot name is plain letters only (no accents or ñ) and at most 10 characters: the firmware cannot store more. |
| <a id="low_battery_threshold"></a>`low_battery_threshold` | `20` | Battery percentage below which the robot counts as low: the status bar turns red and says "Low battery!", a warning appears once each time the level drops below it, and installing firmware (restore, projects) asks for confirmation. Hovering the battery chip shows when it got low. `zowi_cli` uses it too (`restore`, `alarm`, `adivinawi`, `control`, shell). Replaces `restore_low_battery_threshold`. |

### Firmware restore

| Key | Default | Meaning and values |
|-----|---------|--------------------|
| <a id="factory_firmware_path"></a>`factory_firmware_path` | `qrc:/firmware/ZOWI_BASE_v2.hex` | Firmware file used by Settings → restore factory firmware. |
| <a id="restore_simulate_low_battery"></a>`restore_simulate_low_battery` | `false` | `true` forces the low-battery warning, for testing the dialog. |

### Logging and development

| Key | Default | Meaning and values |
|-----|---------|--------------------|
| <a id="log_file_level"></a>`log_file_level` | `info` | Minimum severity written to the daily log files of the app and of `zowi_cli` (see [Logs](ZOWI_CLI_HOWTO.md#logs)): `debug`, `info`, `warn` (or `warning`), `error`; unknown values mean `info`. `debug` keeps everything, including the traffic with the robot (most of the lines); `info` keeps connections, errors and the start-up lists. It does not change the terminal ([`log_level`](#log_level)). Set `debug` to look into a problem with the robot. |
| <a id="log_keep_days"></a>`log_keep_days` | `30` | How many days of daily log files are kept. At start, the app and `zowi_cli` delete their files (`ZowiDesktop-…` and `ZowiCLI-…`) that are this many days old or older: with `30`, today and the 29 days before it stay. `0` keeps every file. Anything that is not a whole number of 0 or more means `30`. |
| <a id="log_level"></a>`log_level` | `info` | Minimum severity shown in the terminal: `debug`, `info`, `warn` (or `warning`), `error`. The daily log files have their own level, [`log_file_level`](#log_file_level). In `zowi_cli`, only `debug` changes the terminal (it shows debug messages). The Debian package sets `warn`. |
| <a id="log_startup_config"></a>`log_startup_config` | `true` | `true` / `false`. At start, the app writes to the log at `info` level the path of the system and user config files, whether they exist, and each key they hold with its value and state (`active`, `overridden`, `ignored`, and `unknown key` for a likely typo). It then lists the `ZOWI_*` environment variables that are set, in the same way (`ignored` when `allow_environment_config` is false, `overridden` when the system file sets that key). `false` leaves them out. |
| <a id="log_startup_session"></a>`log_startup_session` | `true` | `true` / `false`. At start, the app writes the session values (the saved robot, the chosen language, the wizard and similar) to the log at `info` level, one line per key. `false` leaves them out. |
| <a id="dev_mode"></a>`dev_mode` | `false` | `true` / `false`. Shows the development overlay (reset buttons and similar). The `DEV_MODE` environment variable overrides it. The Debian package sets `false`. |
| <a id="disabled_opacity"></a>`disabled_opacity` | `0.65` | How faded the controls look when they cannot be used right now: no robot connected (Gamepad panels, Mouths, Gestures, Sounds, games, Settings options that need a robot), the project install button and other disabled buttons. `1` = not faded, lower = more faded. Between `0.1` and `1`; invalid values fall back to `0.65`. Locked achievements keep their own 0.4. |

**What reaches the log.** The terminal gets the messages at [`log_level`](#log_level) or above, and the daily file those at [`log_file_level`](#log_file_level) or above (by default `INFO` and up; with `debug`, also the traffic with the robot and the connection state, most of the lines). Qt's own categories (`qt.bluetooth.*`, `qt.qml.*` and the rest) are a different matter: their `DEBUG` (and for some, `INFO`) messages are switched off inside Qt by default, so they are never generated and reach neither the terminal nor the file, whatever `log_level` says. To see them, start the app with Qt's `QT_LOGGING_RULES` variable, for example:

```bash
QT_LOGGING_RULES="qt.bluetooth*=true" ZowiDesktop
```

Several rules go separated by `;` (`"qt.bluetooth*=true;qt.qml.binding*=true"`). The lines then go to the terminal and to the daily file, when `log_level` and `log_file_level` let them through. This is a Qt variable, not a `ZOWI_*` key: it is not a config setting and the start-up list does not show it.

### Ranking

| Key | Default | Meaning and values |
|-----|---------|--------------------|
| <a id="projects_quiz_wait"></a>`projects_quiz_wait` | `true` | `true` / `false`. After a failed project quiz the project waits for a while before it can be tried again. `false` turns that waiting off for everyone. If no override layer (system file, environment, user file) defines this key, a choice left with `zowi_cli projects quiz-wait on|off` (saved in the user's session) applies instead of the compiled `true`; and `Ctrl+Shift+Q` switches it at run time (only when `achievements_allow_shortcuts` is on). |
| <a id="ranking_enabled"></a>`ranking_enabled` | `true` | `true` / `false`. When `false` the ranking is hidden everywhere (buttons, dialog, help paragraph, messages) and nothing is recorded; data already saved is kept and returns when it is turned on again. `zowi_cli ranking` still works. See `RANKING_HOWTO.md`. |
| <a id="ranking_online_allowed"></a>`ranking_online_allowed` | `true` | `true` / `false`. When `false` everything about the **world ranking** is hidden and no request is ever made (set it in the system file to forbid it in a whole installation). Has no effect until the two URLs below are set. |
| <a id="ranking_online_read_url"></a>`ranking_online_read_url` | `https://zowi-ranking.eduardo-millan.workers.dev/ranking.json` | `https://` address of the public world-ranking JSON (or `http://localhost…` for development). While empty, the "World" tab does not exist. Overrides pointing to the former GitHub Pages URL must be updated separately. |
| <a id="ranking_online_submit_url"></a>`ranking_online_submit_url` | *(empty)* | Base `https://` address of the ranking server (the Worker, e.g. `https://zowi-ranking.<name>.workers.dev`; the app adds `/submit` and `/delete`), or `http://localhost…` for development. While empty, the "Share my score" checkbox does not exist. Sharing is the user's choice (off by default, session key `ranking_share_online`). |

### Achievements

See [ACHIEVEMENTS_HOWTO.md](ACHIEVEMENTS_HOWTO.md).

| Key | Default | Meaning and values |
|-----|---------|--------------------|
| <a id="achievements_allow_shortcuts"></a>`achievements_allow_shortcuts` | `false` | `true` / `false`. Enables the administration shortcuts: the keys that switch the achievements layer, its content locking and the quiz wait at run time (`Ctrl+Shift+A`, `Ctrl+Shift+L`, `Ctrl+Shift+Q`) and the panel opened by ten quick clicks on the MAC. While it is `false`, those keys and the seventh click show a short notice that the shortcuts are off (and whether the system file or the factory value decides it), and the status bar detail panel lists "Shortcuts: off". Like `allow_user_config`, it is read **only** from the system file (`/etc/ZowiDesktop/config.json`) or the compiled default: the user file and the environment cannot turn it on. |
| <a id="achievements_enabled"></a>`achievements_enabled` | `true` | `true` / `false`. Master switch of the whole layer (a `zowi_cli achievements layer` choice in the session applies only when no override layer sets this key). When `false` nothing is recorded, shown or locked: the Home button, the Settings entry and the notices are hidden and every movement and the Mouths Editor are available from the start. Saved progress is kept. |
| <a id="achievements_lock_content"></a>`achievements_lock_content` | `true` | `true` / `false`. When `false` achievements never lock content (the five gamepad movements and the Mouths Editor): they are only collectibles. A `zowi_cli achievements locking` choice in the session applies only when no override layer sets this key. |
| <a id="projects_progressive_unlock"></a>`projects_progressive_unlock` | `true` | `true` / `false`. Projects open one after another, in the order of `projects/index.json`: each one needs the quiz of the previous one to be passed. Only applies while achievements lock content (`achievements_lock_content`, also switched by `Ctrl+Shift+L`); with `false` all projects are open from the start. |
| <a id="achievements_notify"></a>`achievements_notify` | `true` | `true` / `false`. Show the "You have unlocked" dialog (the achievement is recorded either way). |
| <a id="achievements_robot_celebration"></a>`achievements_robot_celebration` | `true` | `true` / `false`. The connected robot plays the VICTORY gesture on every unlock. |
| <a id="achievements_days_of_use"></a>`achievements_days_of_use` | `4` | Distinct days the app must be opened to unlock `fart`. Positive integer; invalid values fall back to `4`. |
| <a id="achievements_easter_egg"></a>`achievements_easter_egg` | `true` | `true` / `false`. The three hidden corner areas of the achievements screen that unlock everything. |
| <a id="achievements_choreography_kinds"></a>`achievements_choreography_kinds` | `3` | Kinds of item (movement, animation, mouth) a Timeline sequence must use, played to the end, to unlock `choreographer`. 1 to 3 make sense. Positive whole number; anything else falls back to the default. |
| <a id="achievements_dance_movements"></a>`achievements_dance_movements` | `3` | Different movements a Timeline sequence must have, played to the end, to unlock `ascending_turn`. Positive whole number; anything else falls back to the default. |
| <a id="achievements_memory_elephant_score"></a>`achievements_memory_elephant_score` | `20` | Points to reach in Memory to unlock `memory_elephant`. Positive whole number; anything else falls back to the default. |
| <a id="achievements_memory_score"></a>`achievements_memory_score` | `12` | Points to reach in Memory to unlock `in_love`. Positive whole number; anything else falls back to the default. |
| <a id="achievements_mouths_level"></a>`achievements_mouths_level` | `8` | Level to reach in Draw the mouths to unlock `mouths_editor`. Positive whole number; anything else falls back to the default. |
| <a id="achievements_mouths_sent"></a>`achievements_mouths_sent` | `10` | Different mouths to send to the robot to unlock `mouth_artist`. Positive whole number; anything else falls back to the default. |
| <a id="achievements_podium_places"></a>`achievements_podium_places` | `3` | Best world-ranking position that unlocks `podium` (3 = top 3). Positive whole number; anything else falls back to the default. |
| <a id="achievements_sounds_played"></a>`achievements_sounds_played` | `10` | Different sounds to play on the robot to unlock `dj`. Positive whole number; anything else falls back to the default. |
| <a id="achievements_timeline_chips"></a>`achievements_timeline_chips` | `15` | Items a Timeline sequence must have, played to the end, to unlock `anxious`. Positive whole number; anything else falls back to the default. |

### Window and messages

| Key | Default | Meaning and values |
|-----|---------|--------------------|
| <a id="tooltips_enabled"></a>`tooltips_enabled` | `true` | `true` / `false`. Small help texts that appear when the mouse rests on a button (gamepad, games, Home and back buttons). `false` turns them all off. Read once at start-up. |
| <a id="window_size_ratio"></a>`window_size_ratio` | `0.75` | Number. Window size at start as a fraction of the screen (width and height). Invalid values fall back to `0.75`. The window never gets smaller than 480×360. |
| <a id="single_instance"></a>`single_instance` | `true` | `true` / `false`. Only one ZowiDesktop window at a time: if the app is opened again, the open window comes to the front and shows "ZowiDesktop is already open." and the new copy closes. `false` lets several copies run. The check is per user (the home folder decides). The copy that closes writes a `warn` line to the daily log. |
| <a id="status_bar_height"></a>`status_bar_height` | `64` | Integer, in logical pixels. Height of the status bar at the top of the screens; the face, texts and labels inside scale with it. Values outside 36–96 are clamped; an invalid value falls back to `64`. |
| <a id="status_bar_show_player"></a>`status_bar_show_player` | `true` | `true` / `false`. Shows the current ranking player and its total score ("Player-971" and "175") in the status bar. Hidden anyway when `ranking_enabled` is `false` or there is no player yet. |
| <a id="message_duration"></a>`message_duration` | `3500` | Milliseconds a message bar of the app stays visible. An invalid value uses the default. |
| <a id="key_notice_duration"></a>`key_notice_duration` | `1200` | Milliseconds the notice of a pressed key (gamepad keys and the global keyboard control) stays visible. It is shorter than `message_duration` so the notices of quick key presses do not pile up. An invalid value uses the default. |
| <a id="press_effect_scale"></a>`press_effect_scale` | `0.95` | Size of a button or tile while it is pressed, as a fraction of its normal size (`1` = it does not shrink; values are kept between `0.5` and `1`). |
| <a id="press_effect_shade"></a>`press_effect_shade` | `0.12` | How dark the soft shade over a pressed button or tile is, from `0` (no shade) to `1` (black). |
| <a id="button_emojis"></a>`button_emojis` | `true` | `true` / `false`. Shows an emoticon in front of the text of the buttons (e.g. `▶️ Continuar`, `✖️ Cerrar`) to make them easier to recognise. `false` leaves only the text. Buttons that are only a picture (Gamepad, flags, arrows) are not affected. |
| <a id="button_quit_visible"></a>`button_quit_visible` | `false` | `true` shows a **Quit** button on the start screen. |
| <a id="button_scan_visible"></a>`button_scan_visible` | `false` | `true` also shows the scan/stop button while searching or when results are present. Retry is always available when a search finishes without results. |
| <a id="calibrated_close_delay"></a>`calibrated_close_delay` | `5000` | Milliseconds the "Zowi is calibrated" celebration stays on screen after a calibration is saved, before going back (a tap closes it earlier). `0` closes it at once. |

### Help dialogs and games

| Key | Default | Meaning and values |
|-----|---------|--------------------|
| <a id="memory_help"></a>`memory_help` | `always` | Memory game "How to play": `always` opens it every time you enter; any other value opens it only the first time. |
| <a id="mouths_help"></a>`mouths_help` | `always` | Same for the Draw the mouths game. |
| <a id="timeline_help"></a>`timeline_help` | `always` | Same for the Timeline editor. |
| <a id="mouths_target_onscreen"></a>`mouths_target_onscreen` | `always` | Draw the mouths: where the target mouth is shown on screen. `always`, `never`, or `auto` (only while the robot is not connected). |

### Timeline

| Key | Default | Meaning and values |
|-----|---------|--------------------|
| <a id="timeline_selectors_as_dialogs"></a>`timeline_selectors_as_dialogs` | `true` | `true` opens the movement, gesture and mouth pickers as dialogs; `false` opens them as full screens. |
| <a id="timeline_selector_dialog_size_ratio"></a>`timeline_selector_dialog_size_ratio` | `0.8` | Number between 0 and 1: size of those picker dialogs as a fraction of the window. |

### Links and images

| Key | Default | Meaning and values |
|-----|---------|--------------------|
| <a id="gamepad_enabled"></a>`gamepad_enabled` | `true` | `true` / `false`. Reads a real game controller (USB or Bluetooth) plugged into the computer. `false` switches the controller off completely (the app does not even look for one, and the Settings option "Control with a game controller from any screen" is not listed). Builds without SDL2 never see a controller. See [GAMEPAD_HOWTO.md](GAMEPAD_HOWTO.md). |
| <a id="gamepad_global_control"></a>`gamepad_global_control` | `false` | Default of the Settings option "Control with a game controller from any screen". Off: the controller drives the robot only on the Gamepad screen. On: it also works on Home, Settings, Sounds, Mouths and Gestures (never in games, projects, the wizard or while a dialog is open, and only while the window is active). The person's own choice is saved in the session (`gamepadGlobalControl`) and wins over this default. Independent of `keyboard_global_control`. |
| <a id="keyboard_effect_opacity"></a>`keyboard_effect_opacity` | `0.7` | Opacity of that big button (`1` = solid, lower = more transparent). Between `0.1` and `1`; invalid values fall back to `0.65`. While it shows, it looks pressed (pressed image and a small shrink). |
| <a id="keyboard_effect_size"></a>`keyboard_effect_size` | `0.5` | With the keyboard control option on, the button of the key pressed appears in the middle of the window and grows up to this fraction of the window's shorter side, then fades away. Between `0.1` and `1`; invalid values fall back to `0.5`. |
| <a id="keyboard_global_control"></a>`keyboard_global_control` | `false` | Default of the Settings option "Control Zowi with the keyboard from any screen". Off: the keys (arrows / `W A S D`, `Q E`, `+` `-` and the action letters) drive the robot only on the Gamepad screen. On: they also work on Home, Settings, Sounds, Mouths and Gestures (never in games, projects, the wizard, dialogs or text fields). The person's own choice is saved in the session and wins over this default. |
| <a id="know_more"></a>`know_more` | `https://eduardomillan.github.io/ZowiDesktop` | Web page opened by the "Learn more" link of the Welcome screen. The app appends `/` and the two letters of its language (`es`, `ca`, `va`, `en`, `fr`, `bg`, `de`, `it`, `pt`, `ru`), with no slash at the end: `…/ZowiDesktop/va`. **A school that points it to its own page needs one folder (or address) per language under it**, or the link gives a "page not found". |
| <a id="help_url"></a>`help_url` | `https://eduardomillan.github.io/ZowiDesktop` | Web page opened by the "Help" entry in Settings. The app appends `/`, the two letters of its language and `/` (`…/ZowiDesktop/va/`), so the user guide opens in the language the app shows; a slash at the end of the value is ignored. **A school that points it to its own page needs one folder per language under it** (`es/`, `ca/`, `va/`, `en/`, `fr/`, `bg/`, `de/`, `it/`, `pt/`, `ru/`), or Help gives a "page not found". |
| <a id="splash_flag_size"></a>`splash_flag_size` | `60` | Diameter, in logical pixels, of the round language flags on the start screen when the window is 600 px tall; it grows and shrinks with the window (from half to 1.6 times this value, and always small enough for the whole row of ten flags to fit). The selected flag is a little bigger. Kept between `24` and `120`; invalid values fall back to `60`. |
| <a id="splash_image"></a>`splash_image` | `qrc:/images/android/hello_image.png` | Logo on the start screen. |
| <a id="splash_anim_enabled"></a>`splash_anim_enabled` | `true` | `false` turns off the logo animation on the start screen. |
| <a id="splash_anim_delay"></a>`splash_anim_delay` | `1000` | Milliseconds between opening the start screen and the first logo animation. |
| <a id="splash_anim_cooldown"></a>`splash_anim_cooldown` | `3000` | Milliseconds after an animation starts during which clicks on the logo are ignored (the cursor is an arrow meanwhile, and when it ends the robot flashes). Keep it above ~1400 (the longest animation): with a shorter value the flash is skipped while an animation is still running. |
| <a id="start_image"></a>`start_image` | `qrc:/images/android/pressed_animation_sleppy_button.png` | Image on the welcome screen. |
| <a id="welcome_image"></a>`welcome_image` | `qrc:/images/android/welcome_image.png` | Image on the first wizard page. |
| <a id="zowi_found_image"></a>`zowi_found_image` | `qrc:/images/android/zowi_found_image.png` | Image when a Zowi is found (wizard, rename). |
| <a id="zowi_not_found_image"></a>`zowi_not_found_image` | `qrc:/images/android/zowi_not_found_image.png` | Not read at the moment. |

### Colors

All colors are CSS-style text (`#rrggbb`). **Every color of the app is one of these keys**:
the screens read them through the `Theme` module (`Theme.primary` for `color_primary`,
`Theme.bgApp` for `color_bg_app`) and carry no color of their own, so an installation can change
any of them in the layers above. The only exceptions are the flags (the colors of the countries) and
the developer-only screens. See [COLORS_HOWTO.md](COLORS_HOWTO.md).

| Key | Default | Used for |
|-----|---------|----------|
| <a id="color_primary"></a>`color_primary` | `#2d5a2d` | Main text and outlines. |
| <a id="color_accent"></a>`color_accent` | `#21a69b` | Accent buttons, highlights. |
| <a id="color_accent_pressed"></a>`color_accent_pressed` | `#17736c` | Accent buttons while pressed. |
| <a id="color_error"></a>`color_error` | `#c0392b` | Error messages. |
| <a id="color_danger"></a>`color_danger` | `#e74c3c` | Destructive actions (disconnect, forget). |
| <a id="color_warning"></a>`color_warning` | `#e67e22` | Warnings and notices. |
| <a id="color_warning_text"></a>`color_warning_text` | `#f1c40f` | Text on the message bar. |
| <a id="color_bg_app"></a>`color_bg_app` | `#f4f9f4` | App background. |
| <a id="color_bg_hover"></a>`color_bg_hover` | `#e0f0e0` | Hover / highlighted rows. |
| <a id="color_bg_connecting"></a>`color_bg_connecting` | `#eaf2fb` | Status bar while connecting. |
| <a id="color_bg_connected"></a>`color_bg_connected` | `#e8f5e8` | Connected state backgrounds. |
| <a id="color_bg_key_notice"></a>`color_bg_key_notice` | `#ffffff` | Message bar background of the notice that names the action of each key pressed (keyboard control). |
| <a id="color_bg_low_battery"></a>`color_bg_low_battery` | `#fdecea` | Status bar with low battery. |
| <a id="color_bg_disconnected"></a>`color_bg_disconnected` | `#fff3e0` | Status bar when disconnected. |
| <a id="color_bg_disabled"></a>`color_bg_disabled` | `#e6e6e6` | Disabled controls. |
| <a id="color_fg_disabled"></a>`color_fg_disabled` | `#9e9e9e` | Text on disabled controls. |
| <a id="color_border_disabled"></a>`color_border_disabled` | `#c8c8c8` | Borders of disabled controls. |
| <a id="color_fg_connecting"></a>`color_fg_connecting` | `#2980b9` | Text while connecting. |
| <a id="color_firmware"></a>`color_firmware` | `#8a6d1f` | Firmware / update indicators. |
| <a id="color_primary_pressed"></a>`color_primary_pressed` | `#1f4a1f` | Primary buttons while pressed. |
| <a id="color_danger_pressed"></a>`color_danger_pressed` | `#c0392b` | Destructive buttons while pressed. |
| <a id="color_warning_pressed"></a>`color_warning_pressed` | `#d35400` | Warning buttons while pressed. |
| <a id="color_danger_strong"></a>`color_danger_strong` | `#d32f2f` | Strong red of the ranking dialog (errors and the delete button). |
| <a id="color_surface"></a>`color_surface` | `#ffffff` | Cards, dialogs and panels (white). |
| <a id="color_text"></a>`color_text` | `#222222` | Main dark text (the status bar details). |
| <a id="color_text_secondary"></a>`color_text_secondary` | `#666666` | Secondary grey text (labels). |
| <a id="color_text_inverse"></a>`color_text_inverse` | `#ffffff` | Text and icons over coloured fills (white). |
| <a id="color_text_key_notice"></a>`color_text_key_notice` | `#e67e22` | Letters of the keyboard-control notice (orange) on `color_bg_key_notice`. |
| <a id="color_text_notice"></a>`color_text_notice` | `#f1c40f` | Letters of the informational notices on `color_bg_notice`. |
| <a id="color_text_on_neutral"></a>`color_text_on_neutral` | `#333333` | Text on neutral buttons. |
| <a id="color_text_on_warning"></a>`color_text_on_warning` | `#5d3a1a` | Dark brown text on the yellow buttons. |
| <a id="color_text_warning"></a>`color_text_warning` | `#a0522d` | Brown text of the start screen notice. |
| <a id="color_neutral"></a>`color_neutral` | `#cccccc` | Neutral buttons and inactive page dots (grey). |
| <a id="color_scrim"></a>`color_scrim` | `#000000` | Dark layer behind the modal dialogs (each screen sets its opacity). |
| <a id="color_highlight"></a>`color_highlight` | `#ffda00` | Yellow panel behind the robot picture on the scan screen. |
| <a id="color_border"></a>`color_border` | `#dcebe1` | Light borders (the device buttons of the scan list). |
| <a id="color_bg_dialog"></a>`color_bg_dialog` | `#fdfbe7` | Background of the confirmation and choice dialogs (cream). |
| <a id="color_bg_soft"></a>`color_bg_soft` | `#dff3ea` | Soft green panels (the scan and pairing banners). |
| <a id="color_bg_pressed"></a>`color_bg_pressed` | `#d9eee8` | Device buttons of the scan list while pressed. |
| <a id="color_bg_neutral"></a>`color_bg_neutral` | `#f0f1f2` | Status bar when there is no registered or connected robot. |
| <a id="color_bg_notice"></a>`color_bg_notice` | `#1f5f9e` | Message bar background for informational notices (e.g. the achievements shortcuts). |
| <a id="color_bg_danger_pressed"></a>`color_bg_danger_pressed` | `#fde8e8` | Red outlined buttons while pressed (ranking delete). |
| <a id="color_accent_dark"></a>`color_accent_dark` | `#0f4f4a` | Dark teal of the progress track in the firmware install window. |
| <a id="color_fg_demo"></a>`color_fg_demo` | `#616161` | Status bar face in demo mode. |
| <a id="color_chip_player"></a>`color_chip_player` | `#2f6f5e` | Status bar chip of the current player. |
| <a id="color_chip_score"></a>`color_chip_score` | `#ff9f1a` | Score on the player chip. |
| <a id="color_chip_animation"></a>`color_chip_animation` | `#eb0028` | Timeline chips of animations. |
| <a id="color_chip_animation_dark"></a>`color_chip_animation_dark` | `#a4001b` | Shadow of the animation chips. |
| <a id="color_chip_mouth"></a>`color_chip_mouth` | `#f6a000` | Timeline chips of mouths. |
| <a id="color_chip_mouth_dark"></a>`color_chip_mouth_dark` | `#ab6f00` | Shadow of the mouth chips. |
| <a id="color_grid_bg"></a>`color_grid_bg` | `#cdeccd` | Background of the Mouths Editor grid. |
| <a id="color_grid_border"></a>`color_grid_border` | `#000000` | Cell borders of the Mouths Editor grid. |

## Keys in alphabetical order

Every key, linked to its description.

- [`achievements_choreography_kinds`](#achievements_choreography_kinds) — Achievements
- [`achievements_dance_movements`](#achievements_dance_movements) — Achievements
- [`achievements_days_of_use`](#achievements_days_of_use) — Achievements
- [`achievements_easter_egg`](#achievements_easter_egg) — Achievements
- [`achievements_allow_shortcuts`](#achievements_allow_shortcuts) — Achievements
- [`achievements_enabled`](#achievements_enabled) — Achievements
- [`achievements_lock_content`](#achievements_lock_content) — Achievements
- [`achievements_memory_elephant_score`](#achievements_memory_elephant_score) — Achievements
- [`achievements_memory_score`](#achievements_memory_score) — Achievements
- [`achievements_mouths_level`](#achievements_mouths_level) — Achievements
- [`achievements_mouths_sent`](#achievements_mouths_sent) — Achievements
- [`achievements_notify`](#achievements_notify) — Achievements
- [`achievements_podium_places`](#achievements_podium_places) — Achievements
- [`achievements_robot_celebration`](#achievements_robot_celebration) — Achievements
- [`achievements_sounds_played`](#achievements_sounds_played) — Achievements
- [`achievements_timeline_chips`](#achievements_timeline_chips) — Achievements
- [`allow_environment_config`](#allow_environment_config) — Configuration layers
- [`allow_user_config`](#allow_user_config) — Configuration layers
- [`button_emojis`](#button_emojis) — Window and messages
- [`button_quit_visible`](#button_quit_visible) — Window and messages
- [`button_scan_visible`](#button_scan_visible) — Window and messages
- [`calibrated_close_delay`](#calibrated_close_delay) — Window and messages
- [`color_accent`](#color_accent) — Colors
- [`color_accent_dark`](#color_accent_dark) — Colors
- [`color_accent_pressed`](#color_accent_pressed) — Colors
- [`color_bg_app`](#color_bg_app) — Colors
- [`color_bg_connected`](#color_bg_connected) — Colors
- [`color_bg_connecting`](#color_bg_connecting) — Colors
- [`color_bg_danger_pressed`](#color_bg_danger_pressed) — Colors
- [`color_bg_dialog`](#color_bg_dialog) — Colors
- [`color_bg_disabled`](#color_bg_disabled) — Colors
- [`color_bg_disconnected`](#color_bg_disconnected) — Colors
- [`color_bg_hover`](#color_bg_hover) — Colors
- [`color_bg_key_notice`](#color_bg_key_notice) — Colors
- [`color_bg_low_battery`](#color_bg_low_battery) — Colors
- [`color_bg_neutral`](#color_bg_neutral) — Colors
- [`color_bg_notice`](#color_bg_notice) — Colors
- [`color_bg_pressed`](#color_bg_pressed) — Colors
- [`color_bg_soft`](#color_bg_soft) — Colors
- [`color_border`](#color_border) — Colors
- [`color_border_disabled`](#color_border_disabled) — Colors
- [`color_chip_animation`](#color_chip_animation) — Colors
- [`color_chip_animation_dark`](#color_chip_animation_dark) — Colors
- [`color_chip_mouth`](#color_chip_mouth) — Colors
- [`color_chip_mouth_dark`](#color_chip_mouth_dark) — Colors
- [`color_chip_player`](#color_chip_player) — Colors
- [`color_chip_score`](#color_chip_score) — Colors
- [`color_danger`](#color_danger) — Colors
- [`color_danger_pressed`](#color_danger_pressed) — Colors
- [`color_danger_strong`](#color_danger_strong) — Colors
- [`color_error`](#color_error) — Colors
- [`color_fg_connecting`](#color_fg_connecting) — Colors
- [`color_fg_demo`](#color_fg_demo) — Colors
- [`color_fg_disabled`](#color_fg_disabled) — Colors
- [`color_firmware`](#color_firmware) — Colors
- [`color_grid_bg`](#color_grid_bg) — Colors
- [`color_grid_border`](#color_grid_border) — Colors
- [`color_highlight`](#color_highlight) — Colors
- [`color_neutral`](#color_neutral) — Colors
- [`color_primary`](#color_primary) — Colors
- [`color_primary_pressed`](#color_primary_pressed) — Colors
- [`color_scrim`](#color_scrim) — Colors
- [`color_surface`](#color_surface) — Colors
- [`color_text`](#color_text) — Colors
- [`color_text_inverse`](#color_text_inverse) — Colors
- [`color_text_key_notice`](#color_text_key_notice) — Colors
- [`color_text_notice`](#color_text_notice) — Colors
- [`color_text_on_neutral`](#color_text_on_neutral) — Colors
- [`color_text_on_warning`](#color_text_on_warning) — Colors
- [`color_text_secondary`](#color_text_secondary) — Colors
- [`color_text_warning`](#color_text_warning) — Colors
- [`color_warning`](#color_warning) — Colors
- [`color_warning_pressed`](#color_warning_pressed) — Colors
- [`color_warning_text`](#color_warning_text) — Colors
- [`connect_timeout`](#connect_timeout) — Connection and robot
- [`dev_mode`](#dev_mode) — Logging and development
- [`disabled_opacity`](#disabled_opacity) — Window and messages
- [`factory_firmware_path`](#factory_firmware_path) — Firmware restore
- [`gamepad_enabled`](#gamepad_enabled) — Gamepad and robot
- [`gamepad_global_control`](#gamepad_global_control) — Gamepad and robot
- [`help_url`](#help_url) — Links and images
- [`key_notice_duration`](#key_notice_duration) — Window and messages
- [`keyboard_effect_opacity`](#keyboard_effect_opacity) — Gamepad and robot
- [`keyboard_effect_size`](#keyboard_effect_size) — Gamepad and robot
- [`keyboard_global_control`](#keyboard_global_control) — Gamepad and robot
- [`know_more`](#know_more) — Links and images
- [`log_file_level`](#log_file_level) — Logging and development
- [`log_keep_days`](#log_keep_days) — Logging and development
- [`log_level`](#log_level) — Logging and development
- [`log_startup_config`](#log_startup_config) — Logging and development
- [`log_startup_session`](#log_startup_session) — Logging and development
- [`low_battery_threshold`](#low_battery_threshold) — Connection and robot
- [`memory_help`](#memory_help) — Help dialogs and games
- [`message_duration`](#message_duration) — Window and messages
- [`mouths_help`](#mouths_help) — Help dialogs and games
- [`mouths_target_onscreen`](#mouths_target_onscreen) — Help dialogs and games
- [`press_effect_scale`](#press_effect_scale) — Window and messages
- [`press_effect_shade`](#press_effect_shade) — Window and messages
- [`projects_progressive_unlock`](#projects_progressive_unlock) — Achievements
- [`projects_quiz_wait`](#projects_quiz_wait) — Achievements
- [`ranking_enabled`](#ranking_enabled) — Ranking
- [`ranking_online_allowed`](#ranking_online_allowed) — Ranking
- [`ranking_online_read_url`](#ranking_online_read_url) — Ranking
- [`ranking_online_submit_url`](#ranking_online_submit_url) — Ranking
- [`restore_simulate_low_battery`](#restore_simulate_low_battery) — Firmware restore
- [`single_instance`](#single_instance) — Window and messages
- [`splash_anim_cooldown`](#splash_anim_cooldown) — Links and images
- [`splash_anim_delay`](#splash_anim_delay) — Links and images
- [`splash_anim_enabled`](#splash_anim_enabled) — Links and images
- [`splash_flag_size`](#splash_flag_size) — Links and images
- [`splash_image`](#splash_image) — Links and images
- [`start_image`](#start_image) — Links and images
- [`startup_connect`](#startup_connect) — Connection and robot
- [`status_bar_height`](#status_bar_height) — Window and messages
- [`status_bar_show_player`](#status_bar_show_player) — Window and messages
- [`timeline_help`](#timeline_help) — Help dialogs and games
- [`timeline_selector_dialog_size_ratio`](#timeline_selector_dialog_size_ratio) — Timeline
- [`timeline_selectors_as_dialogs`](#timeline_selectors_as_dialogs) — Timeline
- [`tooltips_enabled`](#tooltips_enabled) — Window and messages
- [`transport`](#transport) — Connection and robot
- [`usb_baud`](#usb_baud) — Connection and robot
- [`usb_bootloader_baud`](#usb_bootloader_baud) — Connection and robot
- [`welcome_image`](#welcome_image) — Links and images
- [`window_size_ratio`](#window_size_ratio) — Window and messages
- [`zowi_default_name`](#zowi_default_name) — Connection and robot
- [`zowi_found_image`](#zowi_found_image) — Links and images
- [`zowi_mac_prefix`](#zowi_mac_prefix) — Connection and robot
- [`zowi_not_found_image`](#zowi_not_found_image) — Links and images
