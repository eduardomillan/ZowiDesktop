# Zowi CLI — How To

The `zowi_cli` tool provides terminal access to Zowi Desktop's core functionality without launching the GUI.


## Table of Contents

- [Version](#version)
- [Before you start](#before-you-start)
- [Quick reference](#quick-reference)
- [Help](#help)
- [Session](#session)
- [Ranking (admin)](#ranking-admin)
- [Achievements (admin)](#achievements-admin)
- [Projects (admin)](#projects-admin)
- [Config](#config)
- [Logs](#logs)
- [Doctor](#doctor)
- [Ports](#ports)
- [Translate](#translate)
- [Scan](#scan)
- [Connect](#connect)
- [Rename](#rename)
- [Restore](#restore)
- [Alarm](#alarm)
- [Adivinawi](#adivinawi)
- [Disconnect](#disconnect)
- [Status](#status)
- [Control](#control)
- [Move](#move)
- [Gesture](#gesture)
- [Mouth](#mouth)
- [Sing](#sing)
- [Calibrate](#calibrate)
- [Shell](#shell)
- [Test Scripts](#test-scripts)
- [Examples](#examples)
- [Building](#building)
- [GUI and CLI: what each covers](#gui-and-cli-what-each-covers)
- [Planned diagnostic commands](#planned-diagnostic-commands)


## Before you start

**How to start it.** It depends on how Zowi Desktop was installed:

| Installed with | How to run `zowi_cli` |
|----------------|-----------------------|
| `.deb` package (LliureX, Ubuntu) | `zowi_cli <command>`: a system command, from any folder |
| AppImage | `./ZowiDesktop-<version>-x86_64.AppImage cli <command>`; the first time, from a terminal, it offers a shortcut command (see below) |
| Windows (zip or installer) | `zowi_cli.exe <command>`, in the folder of `ZowiDesktop.exe` (or with its full path) |
| Source code | `./cli.sh <command>` from the project folder (builds it first), or `build/src/cli/zowi_cli` |

**Any folder works.** `zowi_cli` carries its default settings, the three bundled
firmwares and the translations inside, so it does not matter where you run it. In the
project's source folder, the files there (`src/config.json`, `src/firmware/`, `i18n/`)
are used instead, so a change to them is seen without rebuilding. `config sources`
shows which defaults are in use.

**AppImage shortcut.** The first time you use `cli` from a terminal, the AppImage offers to
create a link in `~/.local/bin` (suggested name `zowi_cli_img`, you can type another; it must
begin with `zowi_cli`), so you can type `zowi_cli_img status`. Your answer is remembered in
`~/.config/ZowiDesktop/appimage_link`. To ask again (for example after moving the AppImage),
run `./ZowiDesktop-<version>-x86_64.AppImage cli-link`. Flashing
firmware with `--backend serial` is not possible from the AppImage (it cannot get the
`cap_net_admin` capability); Bluetooth and USB, including firmware installation, work.

**Close the app first** when you use a command that talks to the robot. Only one program
can hold the Bluetooth or USB link at a time.

**Permissions (Linux).**

| You want to… | You need | How |
|--------------|----------|-----|
| Use Bluetooth | Access to Bluetooth (most users already have it) | `sudo usermod -aG bluetooth $USER`, then log out and in |
| Use the USB cable | To be in the `dialout` group | `sudo usermod -aG dialout $USER`, then log out and in |
| Flash firmware with `--backend serial` | The `cap_net_admin` capability | `sudo setcap cap_net_admin+ep $(command -v zowi_cli)` (repeat after each update) |

The normal Bluetooth and USB paths, including firmware installation, need nothing else.
`zowi_cli doctor` checks all of this for you.

## Quick reference

```bash
zowi_cli <subcommand> [options]
```

| Subcommand | Description |
|-----------|-------------|
| `--version` | Print CLI version and exit |
| `session` | Manage session data (persistent key-value store) |
| `config` | Read app configuration values, and see which layer each value comes from (`config sources`) |
| `logs` | Read the daily logs of `zowi_cli` and the app (`--path`, `--tail`, `--day`, `--errors`, `--source`) |
| `doctor` | Read-only checks of this machine, the configuration, the saved data and the robot (`--json`, `--network`) |
| `support-bundle` | Pack the doctor report, the settings, the version and the last 7 days of logs into one zip file |
| `version` | Print the version; `--check` looks for a newer one (exit 0 up to date, 1 a new version, 2 the check failed) |
| `ports` | List available USB serial ports (`/dev/ttyUSB*`, `/dev/ttyACM*`) |
| `achievements` | Inspect, unlock or reset the achievements; turn the layer and the locking on or off |
| `projects` | Lift the waiting time after a failed quiz; turn that waiting on or off |
| `translate` | Translate strings using the i18n engine |
| `scan` | Scan for nearby Zowi robots via Bluetooth |
| `connect` | Connect to a Zowi and receive identification data |
| `rename` | Rename a paired Zowi robot |
| `restore` | Restore the original factory firmware/functions |
| `disconnect` | Disconnect and clear pairing data |
| `status` | Show current Zowi connection status |
| `calibrate` | Calibrate the 4 servo trims (interactive wizard or direct) |
| `shell` | Persistent-connection command shell (interactive REPL or batch over one connection) |
| `control` | Interactive keyboard minigame to drive the robot |
| `move` | Send a single movement command (forward, backward, turn, etc.) |
| `gesture` | Play a gesture animation (happy, sad, victory, etc.) |
| `mouth` | Display a mouth/LED pattern (smile, heart, etc.) |
| `sing` | Play a melody/sound (happy, connection, fart, etc.) |
| `alarm` | Install the Robot Alarm firmware |
| `adivinawi` | Install the Adivinawi game firmware |



## Help

```bash
zowi_cli --help              # General help
zowi_cli session --help      # Session subcommand help
zowi_cli config --help       # Config subcommand help
zowi_cli ports --help        # Ports subcommand help
zowi_cli translate --help    # Translate help
zowi_cli scan --help         # Scan help
zowi_cli connect --help      # Connect help
zowi_cli rename --help       # Rename help
zowi_cli restore --help      # Restore help
zowi_cli disconnect --help   # Disconnect help
zowi_cli status --help      # Status help
zowi_cli control --help      # Control (minigame) help
zowi_cli move --help         # Move help
zowi_cli gesture --help      # Gesture help
zowi_cli mouth --help        # Mouth help
zowi_cli sing --help         # Sing help
zowi_cli shell --help        # Shell help
zowi_cli alarm --help        # Alarm help
zowi_cli adivinawi --help    # Adivinawi help
```

## Version

Print the CLI version and exit. The version is read from `CMakeLists.txt` at build time.

```bash
zowi_cli --version
```

Output:

```
0.6.10
```

### Look for a newer version

```bash
zowi_cli version --check
```

Asks the update server the same question as Settings > Search for updates, and says whether a newer version
exists. It asks only when you run it; nothing checks at start-up. The answer comes from GitHub, or from the
EduTicTac apt repository on Linux distributions it supports, the same way the app decides.

| Output | Exit code | Meaning |
|--------|-----------|---------|
| `Up to date (0.14.0).` | 0 | The version is the newest one |
| `A new version is available: 0.14.1 (you have 0.14.0).` and how to get it | 1 | A newer version exists |
| `Could not check for updates: ...` | 2 | The check failed (for example, no network) |

`version` alone prints the version, like `--version`.


## Session

The session store persists data between app launches. Used to track wizard completion, paired device address, etc.

### List all keys

```bash
zowi_cli session list
```

Output:

```
wizardDismissed=false
```

### Get a value

```bash
zowi_cli session get wizardDismissed
```

Output:

```
false
```

### Clear all session data

```bash
zowi_cli session clear
```

Output:

```
Session cleared.
```

Game rankings are **not** session data: they live in their own file
(`ZowiRanking.json`, next to `ZowiApp.json`), so `session clear` never touches
them. Only an admin can delete them with `zowi_cli ranking clear` (see below).

Verify no keys remain:

```bash
$ zowi_cli session list
# (no output)
```

### Set a value

```bash
# Boolean
zowi_cli session set wizardDismissed true

# String
zowi_cli session set activeZowiDeviceName "My Zowi"

# Integer
zowi_cli session set someCounter 42
```

Output:

```
OK
```

Type is auto-detected: `true`/`false` → bool, numeric → int, otherwise → string.

## Ranking (admin)

The ranking is **global**: every game adds to the total of a local player
(`Player-123`, number 100-999). It is stored in `ZowiRanking.json` (same config
directory as the session file `ZowiApp.json`). The GUI can read the ranking and add
scores but never delete anything; these commands are the only way to remove
players.

```bash
zowi_cli ranking list                # every player: total, per-game bests, [active]
zowi_cli ranking clear Player-123    # remove one player (also: clear 123)
zowi_cli ranking clear all           # wipe the whole ranking
```

## Achievements (admin)

The achievements progress is stored in its own file, `ZowiAchievements.json` (same
config directory as the session file), so `session clear` never touches it. The GUI
unlocks achievements by playing; these commands inspect or change the progress (see
[ACHIEVEMENTS_HOWTO.md](ACHIEVEMENTS_HOWTO.md)).

```bash
zowi_cli achievements list             # the 28 achievements: [x] unlocked / [ ] locked, with their kind
zowi_cli achievements unlock crusaito  # unlock one (an unknown id is an error)
zowi_cli achievements unlock all       # unlock everything
zowi_cli achievements lock flapping    # lock one again (its usage counters are kept; an unknown id is an error)
zowi_cli achievements reset            # back to the initial state (everything locked)
zowi_cli achievements layer off        # the whole layer off (on | off | default; no argument shows it)
zowi_cli achievements locking off      # content locking off: everything opens (on | off | default)
```

`layer` and `locking` save an administrator choice in the session file. Order of priority: system file >
environment > user file > **this session choice** > compiled default. So the choice only applies when
`achievements_enabled` / `achievements_lock_content` is not set by a system, environment or user layer; `default` removes it. A running app notices
the change by itself (it watches the session file), so there is no need to restart it. The keyboard switches `Ctrl+Shift+A` and
`Ctrl+Shift+L` are the run-time version of the same.

## Projects (admin)

After a failed quiz the project waits for a while before the quiz can be tried again.
This command lifts that waiting time in the session file (the stars and the rest of
the progress are not touched).

```bash
zowi_cli projects unblock bio1   # lift the wait of one project (by id, see projects/index.json)
zowi_cli projects unblock all    # lift every wait (the default when no id is given)
```

```bash
zowi_cli projects quiz-wait off   # no waiting time after a failed quiz (on | off | default)
```

`quiz-wait` follows the same priority (system > environment > user > session choice > compiled `projects_quiz_wait`) and is the permanent version of `Ctrl+Shift+Q` (saved in the session file, read at
start-up and whenever the file changes; `default` removes the choice, so the config key `projects_quiz_wait` applies again). With it off nothing is blocked and failing a quiz
blocks nothing.

`unblock` knows the project ids because they are compiled in from `projects/index.json` when the CLI is built: an
unknown id is an error that lists the valid ones, wherever the command runs. A wait that **already
ended** is reported ("the wait is already over") and the command asks `Delete the record anyway? [y/N]`;
`--yes` / `-y` answers yes to all. It prints `Unblocked <id>.` for each one it cleared, `Kept <id>.` when you answer no, and `Nothing changed for <id>.` / `No quiz was unblocked.` when there was nothing to clear. A running app notices the change by itself and shows the quiz as open again.

## Config

Read-only access to `src/config.json` (image paths, URLs, etc.).

### List all config keys

```bash
zowi_cli config list
```

Output:

```
know_more=https://eduardomillan.github.io/ZowiDesktop
splash_image=qrc:/images/android/hello_image.png
start_image=qrc:/images/android/pressed_animation_sleppy_button.png
welcome_image=qrc:/images/android/welcome_image.png
```

### Get a value

```bash
zowi_cli config get know_more
```

Output:

```
https://eduardomillan.github.io/ZowiDesktop
```

### Show where each value comes from

```bash
zowi_cli config sources
```

Shows the four layers, highest priority first (system file, environment, user
file, compiled default) and whether each one is in effect, then every key with
its origin and value. The last block lists values that a layer defines but that
has no effect, because the layer is switched off (`allow_user_config` or
`allow_environment_config` is `false`). Example (values shortened):

```
Layers, highest priority first:
  system       /etc/ZowiDesktop/config.json  not found
  environment  ZOWI_<KEY>  off (allow_environment_config is false)
  user         /home/you/.config/ZowiDesktop/config.json  off (allow_user_config is false)
  default      built into zowi_cli

KEY                 ORIGIN       VALUE
know_more           default      https://eduardomillan.github.io/ZowiDesktop
...
Ignored (set by a layer that is switched off, so it has no effect):
  ranking_enabled = false  (user)
```

## Logs

`zowi_cli` and the app each write one log file per day, in the same folder. They are only
appended to; at start, both delete the files that are [`log_keep_days`](CONFIG_HOWTO.md#log_keep_days)
days old or older (30 by default, `0` keeps them all).

| File | Written by |
|------|------------|
| `ZowiCLI-YYYY-MM-DD.log` | `zowi_cli`, created when a command starts |
| `ZowiDesktop-YYYY-MM-DD.log` | the app |

Folder: `~/.local/share/ZowiDesktop/` on Linux (or `$XDG_DATA_HOME/ZowiDesktop`),
`%LOCALAPPDATA%\ZowiDesktop\` on Windows and `~/Library/Application Support/ZowiDesktop/` on macOS.

Each line has the time, the level and, when there is one, the part of the program that wrote it:

```
[2026-12-08 06:43:01.123] WARN (bt) the adapter did not answer
```

The `log_file_level` setting decides which lines both programs write to their files (see [CONFIG_HOWTO](CONFIG_HOWTO.md#log_file_level)).
The logs can contain the Bluetooth address, the robot name and the messages exchanged with the robot
(see [PRIVACY](PRIVACY.md)): look at them before sending them anywhere.

### Where the files are

```bash
zowi_cli logs --path
```

Output (the GUI's file does not exist yet):

```
Folder: /home/you/.local/share/ZowiDesktop
CLI: ZowiCLI-2026-12-08.log
GUI: ZowiDesktop-2026-12-08.log  (not created yet)
```

### Last lines

```bash
zowi_cli logs                 # last 50 lines of today, both files merged by time
zowi_cli logs --tail 20       # last 20 lines
```

When both files are shown, each line ends with `[cli]` or `[gui]`, so you can tell where it comes from.

### Only warnings and errors

```bash
zowi_cli logs --errors
```

A message that goes over several lines is kept whole.

### Another day, or one file only

```bash
zowi_cli logs --day 2026-12-07 --source gui
```

| Option | Meaning |
|--------|---------|
| `--path` | Print the folder and the two file names of the day, then stop |
| `--tail N` | Show the last N lines (default 50) |
| `--day YYYY-MM-DD` | Read that day (default: today) |
| `--errors` | Only warnings and errors |
| `--source cli\|gui\|all` | Which file to read (default: `all`) |

If there is no log for the day, the command says so and exits without an error.

## Doctor

`zowi_cli doctor` checks this machine, the configuration, the saved data and the robot, and prints one
line per check. It only reads: it never installs, changes or repairs anything. Under each warning or
failure there is a `fix:` line with the command to run; the command is not run for you.

```bash
zowi_cli doctor
zowi_cli doctor --json        # for scripts and bug reports
```

Example (abbreviated; the real output shows the paths of your machine):

```
zowi_cli doctor

Bluetooth
  [OK]   bluetooth.adapter   Adapter present, service running, not blocked
  [WARN] bluetooth.flashing  Flashing over Bluetooth needs cap_net_admin on the CLI binary
           fix: sudo setcap cap_net_admin+ep /home/you/ZowiDesktop/build/src/cli/zowi_cli

USB
  [OK]   usb.ports           No USB serial port connected (only needed for USB)
  [N/A]  usb.access          No port to check
...

Result: 0 failure(s), 1 warning(s). Exit code 1.
```

The exit code tells scripts the result: `0` everything is ok (or not applicable), `1` there are
warnings, `2` at least one check fails.

| Group | Check | What it looks at |
|-------|-------|------------------|
| Bluetooth | `bluetooth.adapter` | An adapter is present, the Bluetooth service (`bluetoothd`) runs and rfkill does not block it (Linux) |
| Bluetooth | `bluetooth.flashing` | The CLI binary has `cap_net_admin`, so it can flash over Bluetooth without sudo |
| USB | `usb.ports` | Serial ports (`/dev/ttyUSB*`, `/dev/ttyACM*`) found |
| USB | `usb.access` | The ports can be opened, and the user is in the `dialout` group |
| Config | `config.compiled` | The program's defaults can be read (built into `zowi_cli`, or `src/config.json` in a source folder) |
| Config | `config.layers` | Which layer files are in effect, and values set by a switched-off layer that have no effect |
| Config | `config.values` | `log_level`, `log_file_level`, `log_keep_days` and `low_battery_threshold` have allowed values |
| Data | `data.session`, `data.ranking`, `data.achievements` | The file is valid JSON and can be written. A file that does not exist yet is fine |
| Data | `data.assets` | The locales and the firmware files are found |
| Robot | `robot.registered` | The registered robot, its transport and App ID, and the last known battery |
| Network (`--network` only) | `network.github`, `network.edutictac` | GitHub and the EduTicTac index answer. Without `--network` doctor does not use the network |

`--network` makes one request to GitHub and one to the EduTicTac index (the update source of this system). It is
the only time `doctor` uses the network.

On Windows, `bluetooth.adapter` checks that an adapter is present and turned on, and `bluetooth.flashing` does not
apply. `usb.ports` lists the COM ports, but `usb.access` does not open them: opening a serial port there raises DTR,
which can reset the robot. There is no `dialout` check on Windows.

### JSON

`--json` prints one object: `schema` (1, changes only if the shape changes), `exit_code`, and `checks`,
a list of objects with `id`, `group`, `level` (`ok`, `warn`, `fail` or `n/a`), `message` and `hint`.

The report shows the name and App ID of the registered robot and the folders of the files. Look at it
before you send it to anyone (see [PRIVACY](PRIVACY.md)).

## Support bundle

`zowi_cli support-bundle` packs what a support service needs to see a problem into one zip file:

- `doctor.txt` and `doctor.json`: the checks of `zowi_cli doctor` (without `--network`);
- `config-sources.txt`: each setting and the layer it comes from;
- `version.txt`: the version of `zowi_cli` and of the system;
- `logs/`: the daily logs of `zowi_cli` and of the app for the last 7 days (`--days N` changes it);
- `README.txt`: what the file contains and when it was made.

```bash
zowi_cli support-bundle                      # ZowiSupport-<date>.zip in this folder
zowi_cli support-bundle --days 3 -o soporte.zip
```

The bundle is written where you say and is not sent anywhere: you send it yourself. Nothing is removed or
hidden in it, so the logs and the doctor report can contain the robot's Bluetooth address and name and the
messages exchanged with it. Send the file only to the people who support the installation.

## Ports

List the USB serial ports the CLI can talk to (`/dev/ttyUSB*`, `/dev/ttyACM*`).
Use one of them with `restore`/`alarm`/`adivinawi`/`control` via
`--backend usb --tty <port>`.

```bash
zowi_cli ports
```

Output:

```
Available USB serial ports:
  /dev/ttyUSB0
  /dev/ttyACM0
```

## Translate

Translate source text using the custom JSON-based i18n engine.

### Default locale (es_ES)

```bash
zowi_cli translate -s "Hola mundo"
```

### Specific locale

```bash
zowi_cli translate -l en_US -s "Hola mundo"
zowi_cli translate -l ca_ES -s "Hola mundo"
```

### With context

```bash
zowi_cli translate -c "WelcomeScreen.qml" -s "Start"
```

Available locales: `es_ES`, `ca_ES` (Catalan), `va_ES` (Valencian), `en_US`, `fr_FR`, `bg_BG`, `de_DE`, `it_IT`, `pt_PT`, `ru_RU`. Additional locales can be added by dropping a new `i18n/zowi_<locale>.json` file and updating `TranslationEngine::availableLocales()`.

## Scan

Scan for nearby Zowi robots via Bluetooth.

### Default scan (Zowi devices only, 5 seconds)

```bash
zowi_cli scan
```

### Scan with custom timeout

```bash
zowi_cli scan -t 10    # 10 seconds
zowi_cli scan -t 3     # 3 seconds
```

### Show all Bluetooth devices

```bash
zowi_cli scan --no-filter-name --no-filter-mac
```

### Avoid permission warnings

Bluetooth scanning through BlueZ D‑Bus works for normal users in most setups.
If your user lacks D‑Bus bluetooth access, add it to the `bluetooth` group:

```bash
sudo usermod -aG bluetooth $USER
# log out and back in
```

## Connect

Connect to a Zowi robot by Bluetooth address, receive its identification data (name, app ID, battery level), and save the pairing to session.

The robot reboots and plays its connection animation right after the link
opens, so the identification is requested repeatedly (every 500 ms) until the
robot answers — a single request sent during startup would be swallowed.

### Basic usage

```bash
zowi_cli connect B4:9D:0B:32:41:0E
```

### Scan and pick a robot

Without the address, `connect --scan` first scans for 5 seconds (the same Zowi filters as `scan`),
lists the robots in the order they were found, and connects to the first one. Use `-n` to pick another:

```bash
zowi_cli connect --scan          # the first robot found
zowi_cli connect --scan -n 2     # the second one in the list
```

Output (abbreviated):

```
Scanning for 5s...
2 Zowi robot(s) found:
  1. Zowi [B4:9D:0B:32:41:0E]
  2. Zowi [B4:9D:0B:32:41:2F]
Connecting to robot 1 of 2...
```

`--scan` works over Bluetooth only. It cannot be combined with an address, and `-n` needs `--scan`.
If `-n` is larger than the number of robots found, the command says so and does not connect.

Output:

```
Connecting to B4:9D:0B:32:41:0E...
Connected. Waiting for robot data...

  Name:    Zowi
  App ID:  1
  Battery: 85.0%
  Address: B4:9D:0B:32:41:0E

Pairing saved to session.
```

### Custom timeout

```bash
zowi_cli connect B4:9D:0B:32:41:0E -t 5    # 5 seconds
```

### Verify pairing was saved

```bash
$ zowi_cli session list
activeZowiDeviceAddress=B4:9D:0B:32:41:0E
activeZowiName=Zowi
wizardDismissed=true
```

### Avoid permission warnings

Bluetooth connection through BlueZ D‑Bus works for normal users. See the `scan` section for group requirements:

```bash
zowi_cli connect B4:9D:0B:32:41:0E
```

## Rename

Rename a paired Zowi robot. Connects to the saved device, sends the rename command, and updates the session with the new name.

The name must be **plain letters only** (A–Z, a–z: no accents, no ñ, no digits, spaces or symbols) and **at most 10 characters**: the firmware (zowiLibs `receiveName`) keeps it in an 11-byte buffer and has no room for the terminator after the tenth byte. A longer or invalid name is rejected before connecting. The only exceptions are the firmware's start-up names, accepted only as the whole name: `#` (not baptized: the robot does its longer greeting on every start) and `$` (factory name: on its next start the robot only "is born", stores `#` and stays still until it is restarted).

The robot reboots and plays its connection animation right after the link
opens, so the rename is sent only once the robot has answered a request (the
same readiness gate as `connect`/`status`). If the robot is unreachable or
never becomes ready, the command fails cleanly with a non-zero exit code and
the session is left untouched. Over USB the robot often does not acknowledge
the rename (no `&&F`); the command then warns but still counts as sent.

### Basic usage

```bash
zowi_cli rename MiZowi
```

Output:

```
Connecting to B4:9D:0B:32:41:0E...
Connected. Sending rename command...
Robot renamed to 'MiZowi'.
Session updated.
```

### Verify name was updated

```bash
$ zowi_cli session get activeZowiName
MiZowi
```

### Avoid permission warnings

Same as `connect` — BlueZ D‑Bus works for normal users:

```bash
zowi_cli rename MiZowi
```

## Restore

Restore Zowi's original factory firmware and built-in behaviors. This is useful after loading custom firmware such as Alarm/Guardian or Rock-Paper-Scissors variants.

By default, the CLI uploads the bundled factory firmware (built into `zowi_cli`; in a source folder, this file):

```text
src/firmware/ZOWI_BASE_v2.hex
```

### How it works

The robot is flashed with the **STK500v1 / Optiboot** bootloader protocol — the same
protocol the official Android app uses (`bq/protocol-stk-500-v1`,
`STK500v1.programUsingOptiboot(false, 128)`). It is *not* a raw HEX stream.

Zowi's bootloader runs only briefly after a hardware reset. On the ZUM BT-328 board
the reset is triggered by the **HC‑05 Bluetooth module's STATE pin**, which goes
active when the SPP connection is established — the classic Arduino
auto‑reset, but driven by the *connection* rather than a host DTR line. The
bootloader then waits only a short window (~1 s) for the first `STK_GET_SYNC`.

Two backends can perform the flash:

**BlueZ SPP (default, `--backend bluetooth`).** Uses Qt Bluetooth → BlueZ D‑Bus →
the robot's RFCOMM SPP service. The STATE‑pin reset fires as soon as the SPP
connection is established, so the first `STK_GET_SYNC` sent right after connection
arrives inside the bootloader window. **No `CAP_NET_ADMIN` / root needed.** This
backend replaces the older serial‑TTY approach and is the recommended path.

**Serial / RFCOMM TTY (fallback, `--backend serial` / `--tty`).** Binds an RFCOMM
TTY (`rfcomm bind 0 <address> 1`) and opens it in‑process. The bind itself fires
the reset, so binding and opening must happen in the same process — do *not*
pre‑bind with a separate `rfcomm bind` command. Requires `CAP_NET_ADMIN` (root or
setcap). A brief DTR pulse is also sent for boards that wire DTR→RESET.

Both backends follow the same STK500v1 flow once connected:
1. Connection opened at 9600 8N1.
2. The HEX file is parsed (Intel HEX) and programmed over STK500v1:
   `STK_GET_SYNC` → `STK_ENTER_PROGMODE` → chip‑erase (universal `0xAC 0x80`) →
   for each 128‑byte page: `STK_LOAD_ADDRESS` + `STK_PROG_PAGE` (memtype `'F'`) →
   `STK_LEAVE_PROGMODE` (the bootloader then reboots into the new firmware).
3. The CLI waits for the robot to report its new app ID (`&&I <appId>%%`).

`--protocol stk` is the default. `--protocol raw` streams the HEX verbatim instead
(kept only for experimenting with non‑Optiboot bootloaders).

### Backend selection

| `--backend` | Backend | Needs root / setcap? |
|---|---|---|
| `auto` (default) | Qt Bluetooth SPP (BlueZ) | No |
| `bluetooth` | Qt Bluetooth SPP (BlueZ) | No |
| `serial` | Serial / RFCOMM TTY (`rfcomm bind`) | Yes (`CAP_NET_ADMIN`) |
| `usb` | USB serial (`/dev/ttyUSB*`, `/dev/ttyACM*`) | No |

When `--tty` is given, the serial backend is selected automatically regardless of
`--backend`.

The `usb` backend talks to the robot over a plain USB serial link (no Bluetooth,
no `rfcomm bind`), for machines without a Bluetooth adapter. Use `ports` to list
available serial ports and `--baud` to set the line speed (USB Optiboot is
typically 57600 or 115200). See
[`docs/tests/ZOWI_CLI_HOWTO.md`](../tests/ZOWI_CLI_HOWTO.md) for the full USB
workflow and test scripts.

If using the serial backend, the TTY must be bound and opened in the **same process**
— do **not** pre‑bind with a separate `rfcomm bind` command, because the bind fires
the bootloader reset and the ~1 s window expires before the CLI opens the TTY.

### Privileges: running as your normal user

The **default BlueZ SPP backend does not need any extra privileges**. Simply run:

```bash
./build/src/cli/zowi_cli restore --address B4:9D:0B:32:41:0E
./build/src/cli/zowi_cli alarm  --address B4:9D:0B:32:41:0E
./build/src/cli/zowi_cli status
```

All commands share the same user session, so `status` always shows current data.

If you use the serial backend (`--backend serial` or `--tty`), you still need
`CAP_NET_ADMIN`. Grant it with setcap:

```bash
sudo setcap cap_net_admin+ep build/src/cli/zowi_cli
```

The build applies the capability automatically on every (re)compile via a
post‑build step in `src/cli/CMakeLists.txt` (using `sudo -n`, so it only succeeds
when you already have cached/non‑interactive sudo rights). If it can't, the build
prints a reminder instead of failing.

For fully passwordless builds, allow `setcap` without a password:

```bash
sudo visudo   # add:  youruser ALL=(root) NOPASSWD: /sbin/setcap
```

### Alternative: run as root (serial backend only)

If you use `--backend serial` (or `--tty`) and prefer not to set the capability,
run the flashing command as root **without** `--tty`; the CLI binds and opens the
TTY itself, in‑process. Remember to run `status`/`connect` as root too, or they
will read a different (user) session:

```bash
sudo zowi_cli restore --backend serial --address B4:9D:0B:32:41:0E
sudo zowi_cli alarm  --backend serial --address B4:9D:0B:32:41:0E
```

You may omit `--address` if the device was already paired. You may pass
`--tty /dev/rfcomm0` only if that TTY was created in the *same* process right
before (not via a prior `rfcomm bind`). The CLI releases the auto‑bound TTY
afterwards.

### Basic usage

```bash
./build/src/cli/zowi_cli restore --address B4:9D:0B:32:41:0E
```

Output:

```text
Connecting to B4:9D:0B:32:41:0E...
Connection open.
Bootloader mode: skipping battery check and uploading immediately.
Uploading firmware from src/firmware/ZOWI_BASE_v2.hex...
  Progress: 100%
Waiting for the restored firmware to report its app ID...
Factory firmware restored.
  App ID:  ZOWI_BASE_v2
Session updated.
```

If the bootloader cannot be reached (e.g. the TTY was not reset into the bootloader),
double-check that the RFCOMM TTY was created and that the robot was reachable.

### Custom firmware path

```bash
zowi_cli restore -f /path/to/ZOWI_BASE_v2.hex
```

### Low battery handling

The restore flow follows the Android app's battery warning threshold, **50%** by default. It is the `low_battery_threshold` key of `config.json` (the same one the GUI uses; see [CONFIG_HOWTO.md](CONFIG_HOWTO.md)).

If the robot reports less than that battery level, the command stops unless you explicitly continue:

```bash
zowi_cli restore --force-low-battery
```

### Custom timeout

```bash
zowi_cli restore -t 15
```

## Alarm

Install the Robot Alarm firmware (project "Robot Alarma") on the paired Zowi. This is one of the custom firmware variants that the factory restore can revert.

By default, the CLI uploads the bundled alarm firmware (built into `zowi_cli`; in a source folder, this file):

```text
src/firmware/ZOWI_Alarm_v2.hex
```

### How it works

Identical to `restore` — the CLI connects via the default BlueZ SPP backend
(sudo‑free) and streams the Intel‑HEX firmware over STK500v1. The installed
`ZOWI_Alarm_v2` firmware **persists** on the robot until you run `restore`. See the
`restore` section for the full protocol description, backend selection, and privilege
requirements.

### Basic usage

```bash
./build/src/cli/zowi_cli alarm --address B4:9D:0B:32:41:0E
```

Output:

```text
Connecting to B4:9D:0B:32:41:0E...
Connection open.
Bootloader mode: skipping battery check and uploading immediately.
Uploading firmware from src/firmware/ZOWI_Alarm_v2.hex...
  Progress: 100%
Waiting for the updated firmware to report its app ID...
Alarm firmware installed.
  App ID:  ZOWI_Alarm_v2
Session updated.
```

### Custom firmware path

```bash
zowi_cli alarm -f /path/to/ZOWI_Alarm_v2.hex
```

### Low battery handling

The alarm flow follows the same battery warning threshold (`low_battery_threshold`, 50% by default) as restore:

```bash
zowi_cli alarm --force-low-battery
```

### Custom timeout

```bash
zowi_cli alarm -t 15
```

## Adivinawi

Install the Adivinawi game firmware (project "Adivinawi") on the paired Zowi. Like Alarm, this is one of the custom firmware variants that the factory restore can revert.

By default, the CLI uploads the bundled Adivinawi firmware (built into `zowi_cli`; in a source folder, this file):

```text
src/firmware/ZOWI_Adivinawi_v2.hex
```

### How it works

Identical to `alarm`/`restore` — the CLI connects via the default BlueZ SPP backend
(sudo‑free) and streams the Intel‑HEX firmware over STK500v1. The installed
`ZOWI_Adivinawi_v2` firmware **persists** on the robot until you run `restore`. See the
`restore` section for the full protocol description, backend selection, and privilege
requirements.

### Basic usage

```bash
./build/src/cli/zowi_cli adivinawi --address B4:9D:0B:32:41:0E
```

Output:

```text
Connecting to B4:9D:0B:32:41:0E...
Connection open.
Bootloader mode: skipping battery check and uploading immediately.
Uploading firmware from src/firmware/ZOWI_Adivinawi_v2.hex...
  Progress: 100%
Waiting for the updated firmware to report its app ID...
Adivinawi firmware installed.
  App ID:  ZOWI_Adivinawi_v2
Session updated.
```

### Custom firmware path

```bash
zowi_cli adivinawi -f /path/to/ZOWI_Adivinawi_v2.hex
```

### Low battery handling

The Adivinawi flow follows the same battery warning threshold (`low_battery_threshold`, 50% by default) as restore:

```bash
zowi_cli adivinawi --force-low-battery
```

### Custom timeout

```bash
zowi_cli adivinawi -t 15
```

### USB

Like Alarm, Adivinawi can be flashed over a USB serial link:

```bash
zowi_cli ports
zowi_cli adivinawi --backend usb --tty /dev/ttyUSB0 --baud 115200
```

## Disconnect

Clear all pairing data from the session store.

### Basic usage

```bash
zowi_cli disconnect
```

Output:

```
Disconnected from MiZowi [B4:9D:0B:32:41:0E]
Pairing data cleared.
```

### Verify pairing was cleared

```bash
$ zowi_cli session list
wizardDismissed=false
```

## Status

Show the current Zowi connection status. `status` opens a **live** Bluetooth
connection to the paired robot and reports its real running firmware (name, app ID,
battery), refreshing the session cache. If the robot cannot be reached it falls back
to the last known (cached) values and marks them `(cached)`.

> Note: run `status` as the **same user** that ran `connect`/`restore`/`alarm`. Those
> flashing commands need `CAP_NET_ADMIN`, so either run them with `sudo` (which writes
> the *root* session) or grant the binary the capability and run everything as your
> user — see *Serial / TTY requirements*.

### Basic usage

```bash
zowi_cli status
```

Output when connected:

```
Zowi connected:
  Name:    MiZowi
  Address: B4:9D:0B:32:41:0E
  App ID:  1
  Battery: 85%
  Wizard:  completed
  Transport: Bluetooth
  Situation: Connected (the registered Zowi is connected)
  Last data: 0.2 s ago
```

The last three lines are new. `Transport` is the one the robot was registered with. `Situation`
is the state the app shows too (see [TRANSPORT_HOWTO.md](TRANSPORT_HOWTO.md)), with its explanation in brackets.
`Last data` is the time since the last data from the robot in this run; if the robot could not be reached
it says `none in this run`, which tells a missing robot from one that does not answer.

Output when no device is paired:

```
No Zowi connected.
```

## Control

Interactive keyboard minigame that drives the Zowi robot in real time. Connects
to the paired robot (or to an explicit `--address`) and reads the cursor keys
from the terminal, sending one movement command per key press. Movement
commands follow the firmware serial protocol documented in
`docs/firmware/PROTOCOL.md` (the `M <MoveID> <T> [<MoveSize>]` movement command and the `S`
stop command).

Supports both Bluetooth (default) and USB serial transport. Use `--backend usb`
to drive the robot over a USB cable instead of Bluetooth.

### Backend selection

| `--backend` | Backend | Needs root / setcap? |
|---|---|---|
| `auto` (default) | Uses the transport registered at `connect` time; falls back to Bluetooth | No |
| `bluetooth` | Qt Bluetooth SPP (BlueZ) | No |
| `usb` | USB serial (`/dev/ttyUSB*`, `/dev/ttyACM*`) | No |

When `--tty` is given, the USB serial backend is selected automatically
regardless of `--backend`.

### Controls

All keys are **hold-repeating** (kept held, the command is re-sent every ~200 ms
and the robot stops 1 s after you release). Letter keys are case-insensitive. The letter and digit keys come from the same map the app's Gamepad screen uses (`zowi::keyTokenForChar`), so they work the same on Linux and Windows.

| Key            | Action              | Firmware command           |
|----------------|---------------------|----------------------------|
| `↑` / `W`      | Walk forward        | `M 1 <T>`                  |
| `↓` / `S`      | Walk backward       | `M 2 <T>`                  |
| `←` / `A`      | Moonwalker left     | `M 6 <T> 30`               |
| `→` / `D`      | Moonwalker right    | `M 7 <T> 30`               |
| `Q`            | Turn left           | `M 3 <T>`                  |
| `E`            | Turn right          | `M 4 <T>`                  |
| `J`            | Jump                | `M 11 <T>`                 |
| `U`            | Up/down             | `M 5 <T> 15`               |
| `V`            | Swing               | `M 8 <T> 15`               |
| `T`            | Tiptoe swing        | `M 14 <T> 15`              |
| `F`            | Flapping left       | `M 12 <T> 30`              |
| `R`            | Flapping right      | `M 13 <T> 30`              |
| `B`            | Bend forward        | `M 15 <T>`                 |
| `G`            | Bend backward       | `M 16 <T>`                 |
| `K`            | Shake leg left      | `M 17 <T>`                 |
| `O`            | Shake leg right     | `M 18 <T>`                 |
| `Z`            | Jitter              | `M 19 <T> 15`              |
| `1`            | Crusaito forward    | `M 9 <T> 30`               |
| `2`            | Crusaito backward   | `M 10 <T> 30`              |
| `3`            | Ascending turn      | `M 20 <T> 15`              |
| `+`            | Increase speed      | (changes `T` for next move)|
| `-`            | Decrease speed      | (changes `T` for next move)|
| `ESC` / `Ctrl-C` | Quit              | `S` (stop) on exit         |

Both the cursor keys and the letter/digit keys are supported. The terminal is
switched to raw mode while the minigame runs, so keys are delivered immediately
(no Enter needed) and are not echoed. The original terminal settings are
restored on exit (including on `Ctrl-C`).

When a movement key is pressed, the terminal displays the key token and the
action — `[UP] forward`, `[LEFT] moonwalker left`, and `[M11] jump` or
`[M3] ascend turn` for the mnemonic action keys. When the speed is changed,
`[SPEED: SLOW]` / `[SPEED: MEDIUM]` / `[SPEED: FAST]` is shown.

After 1 second of inactivity, the robot stops and the terminal shows:
`Status: idle. Speed: MEDIUM. Last key: UP (forward)`.

### Basic usage (paired device)

```bash
zowi_cli control
```

### Connect to a specific robot

```bash
zowi_cli control --address B4:9D:0B:32:41:0E
```

### Choose a movement speed

```bash
zowi_cli control --speed slow     # also: medium (default), fast
```

Speed maps to the firmware period `T` in ms: `slow` = 2000, `medium` = 1000,
`fast` = 700 (larger = slower gait).

### Custom connection timeout

```bash
zowi_cli control -t 5    # wait up to 5 seconds for the connection
```

### Drive over USB

```bash
zowi_cli control --backend usb --tty /dev/ttyUSB0
```

Or let the CLI auto-detect the USB port:

```bash
zowi_cli control --backend usb
```

When using USB, the connection timeout is automatically extended to at least 8
seconds to account for the robot's boot delay over serial. The baud rate
defaults to 115200 (the control firmware's rate); override with `--baud` if
needed.

### Behavior notes

- Each key press sends a single gait cycle; hold the key (OS auto-repeat) to
  keep moving.
- `+` and `-` cycle the speed (slow → medium → fast / fast → medium → slow).
  The `--speed` option sets the initial speed; changes during the session
  persist until the next speed change.
- After 1 second of inactivity, a stop command (`S`) is sent automatically.
- On exit the robot receives a stop command (`S`) and the terminal is restored.
- If the battery is below 50% a warning is printed (movement is still allowed).
- If stdin is not a terminal, the minigame refuses to start (it needs the
  keyboard) and exits without driving the robot.

## Move

Send a single movement command to the robot and exit. Unlike `control` (which is
interactive), `move` sends one command and disconnects — useful for scripting
and automation.

### Directions

All 20 firmware movements are accepted. `dir` can be the movement name, a
2-letter alias, or the raw firmware MoveID (e.g. `11` = jump). Sizes use each
builder's default, matching the GUI pad.

| Direction | Alias | MoveID | Firmware command | Description |
|-----------|-------|--------|------------------|-------------|
| `forward` | `fw` | 1 | `M 1 <T>` | Walk forward one gait cycle |
| `backward` | `bk` | 2 | `M 2 <T>` | Walk backward one gait cycle |
| `left` | `lf` | 3 | `M 3 <T>` | Turn left one gait cycle |
| `right` | `rg` | 4 | `M 4 <T>` | Turn right one gait cycle |
| `updown` | `ud` | 5 | `M 5 <T> 15` | Body up/down |
| `moonwalker-left` | `ml` | 6 | `M 6 <T> 30` | Moonwalker dance left |
| `moonwalker-right` | `mr` | 7 | `M 7 <T> 30` | Moonwalker dance right |
| `swing` | `sw` | 8 | `M 8 <T> 15` | Swing |
| `crusaito-forward` | `cf` | 9 | `M 9 <T> 30` | Crusaito forward |
| `crusaito-backward` | `cb` | 10 | `M 10 <T> 30` | Crusaito backward |
| `jump` | `jp` | 11 | `M 11 <T>` | Jump |
| `flapping-left` | `fl` | 12 | `M 12 <T> 30` | Flapping left |
| `flapping-right` | `fr` | 13 | `M 13 <T> 30` | Flapping right |
| `tiptoe-swing` | `ts` | 14 | `M 14 <T> 15` | Tiptoe swing |
| `bend-forward` | `bf` | 15 | `M 15 <T>` | Bend forward |
| `bend-backward` | `bb` | 16 | `M 16 <T>` | Bend backward |
| `shake-leg-left` | `sl` | 17 | `M 17 <T>` | Shake left leg |
| `shake-leg-right` | `sr` | 18 | `M 18 <T>` | Shake right leg |
| `jitter` | `jt` | 19 | `M 19 <T> 15` | Jitter |
| `ascending-turn` | `at` | 20 | `M 20 <T> 15` | Ascending turn |

`left`/`right` also accept `turn-left`/`turn-right`. MoveID `0` is the home
pose; use the `stop` command instead.

### Speed

The `--speed` option controls the gait period `T` in milliseconds (larger = slower):

| Speed | Period (ms) |
|-------|-------------|
| `slow` | 2000 |
| `medium` (default) | 1000 |
| `fast` | 700 |

### List available movements

```bash
zowi_cli move --list
```

Output:

```
Available movements (case-insensitive: name, 2-letter alias or MoveID):
  Directional:
    1: forward (fw)            2: backward (bk)
    3: left/turn-left (lf)     4: right/turn-right (rg)
  Dances & gaits:
    6: moonwalker-left (ml)    7: moonwalker-right (mr)
    9: crusaito-forward (cf)  10: crusaito-backward (cb)
   12: flapping-left (fl)     13: flapping-right (fr)
   20: ascending-turn (at)
  Amplitude & actions:
    5: updown (ud)             8: swing (sw)
   11: jump (jp)              14: tiptoe-swing (ts)
   15: bend-forward (bf)      16: bend-backward (bb)
   17: shake-leg-left (sl)    18: shake-leg-right (sr)
   19: jitter (jt)
Usage: move <dir> [cycles] [speed]
  cycles: gait cycles to run (>= 1, default 1)
  speed:  slow (s), medium (m, default), fast (f)
The robot stops automatically after the requested cycles.
MoveID 0 is the home pose; use the stop command instead.
```

### Basic usage

```bash
zowi_cli move forward              # 1 cycle (default), then stops
zowi_cli move fw 5                 # 5 cycles (abbreviation)
zowi_cli move backward 3 --speed fast
zowi_cli move bk 3 f               # abbreviated speed
zowi_cli move moonwalker-left 2 --speed slow
zowi_cli move jump                 # full name (MoveID 11)
zowi_cli move 11                   # raw MoveID, same as jump
zowi_cli move jt 2 f               # alias: jitter, 2 fast cycles
```

### Options

| Option | Description |
|--------|-------------|
| `direction` | Movement name, 2-letter alias or firmware MoveID 1-20 (see Directions above) (positional argument) |
| `cycles` | Number of gait cycles to run, >= 1 (positional argument, default `1`) |
| `-s, --speed` | Movement speed: `slow`/`s`, `medium`/`m` (default), `fast`/`f` |
| `-a, --address` | Robot Bluetooth address (overrides paired device) |
| `-t, --timeout` | Timeout waiting for connection (seconds, default `5`) |
| `--backend` | `auto` (registered transport), `bluetooth`, or `usb` |
| `--tty` | Serial TTY for USB (e.g. `/dev/ttyUSB0`) |
| `--baud` | Serial baud rate (default `115200`) |
| `-l, --list` | List available movements and exit |

### Notes

- The command is sent only once the robot has answered a request: it reboots
  and plays its connection animation right after the link opens, and anything
  sent during that window is swallowed. Expect ~6–12 s per invocation
  (connect + boot); for several commands in a row, use `shell` instead.
- The robot runs the requested number of gait cycles and then stops
  automatically at home position (`S` is sent after the last cycle, and the
  CLI tracks each cycle through the firmware's per-cycle final acks, printing
  `Cycle k/N`). Without an explicit cycle count exactly one cycle runs.
- `control` remains the interactive driving option (one movement per key
  press, no automatic stop).
- If the battery is below 50% a warning is printed (movement is still allowed).

## Gesture

Play a gesture animation on the robot. Gestures combine servo movements with
mouth expressions and sounds to convey emotions.

### Available gestures

| ID | Name | Description |
|----|------|-------------|
| 1 | `happy` | Happy expression |
| 2 | `super-happy` | Very happy expression |
| 3 | `sad` | Sad expression |
| 4 | `sleeping` | Sleeping expression |
| 5 | `fart` | Fart joke |
| 6 | `confused` | Confused expression |
| 7 | `love` | Love/heart expression |
| 8 | `angry` | Angry expression |
| 9 | `fretful` | Fretful/nervous expression |
| 10 | `magic` | Magic/wizard expression |
| 11 | `wave` | Waving gesture |
| 12 | `victory` | Victory/celebration |
| 13 | `fail` | Failure/sad outcome |

### List available gestures

```bash
zowi_cli gesture --list
```

Output:

```
Available gestures (1-13):
  1: happy        2: super-happy   3: sad          4: sleeping
  5: fart         6: confused      7: love         8: angry
  9: fretful     10: magic        11: wave        12: victory
 13: fail
```

### Basic usage

```bash
zowi_cli gesture victory
zowi_cli gesture happy
zowi_cli gesture 12          # same as victory (by ID)
```

### Options

| Option | Description |
|--------|-------------|
| `gesture` | Gesture name or ID (1-13) (positional argument) |
| `-a, --address` | Robot Bluetooth address (overrides paired device) |
| `-t, --timeout` | Timeout waiting for connection (seconds, default `5`) |
| `--backend` | `auto` (registered transport), `bluetooth`, or `usb` |
| `--tty` | Serial TTY for USB (e.g. `/dev/ttyUSB0`) |
| `--baud` | Serial baud rate (default `115200`) |
| `-l, --list` | List available gestures and exit |

### Notes

- The command is sent only once the robot has answered a request (it reboots
  and plays its connection animation right after the link opens, and anything
  sent during that window is swallowed). Expect ~6–12 s per invocation; for
  several commands in a row, use `shell` instead.
- Gestures are blocking: the robot performs the full animation before accepting
  the next command.
- You can specify the gesture by name (case-insensitive) or by numeric ID.
- The firmware protocol uses 1-based IDs (1-13); the CLI accepts both names and
  IDs.

## Mouth

Display a mouth/LED pattern on the robot's mouth matrix. The mouth is a 5x6 LED
matrix that can display simple icons and expressions.

### Available mouths

| ID | Name | Description |
|----|------|-------------|
| 0 | `zero` | Number 0 |
| 1 | `one` | Number 1 |
| 2 | `two` | Number 2 |
| 3 | `three` | Number 3 |
| 4 | `four` | Number 4 |
| 5 | `five` | Number 5 |
| 6 | `six` | Number 6 |
| 7 | `seven` | Number 7 |
| 8 | `eight` | Number 8 |
| 9 | `nine` | Number 9 |
| 10 | `smile` | Smiling face |
| 11 | `happy-open` | Happy face (mouth open) |
| 12 | `happy-closed` | Happy face (mouth closed) |
| 13 | `heart` | Heart shape |
| 14 | `big-surprise` | Big surprise expression |
| 15 | `small-surprise` | Small surprise expression |
| 16 | `tongue-out` | Tongue sticking out |
| 17 | `vamp1` | Vampire teeth variant 1 |
| 18 | `vamp2` | Vampire teeth variant 2 |
| 19 | `line` | Straight line |
| 20 | `confused` | Confused expression |
| 21 | `diagonal` | Diagonal line |
| 22 | `sad` | Sad face |
| 23 | `sad-open` | Sad face (mouth open) |
| 24 | `sad-closed` | Sad face (mouth closed) |
| 25 | `ok` | OK symbol |
| 26 | `x` | X mark |
| 27 | `interrogation` | Question mark |
| 28 | `thunder` | Lightning bolt |
| 29 | `culito` | Butt shape |
| 30 | `angry` | Angry expression |

### List available mouths

```bash
zowi_cli mouth --list
```

Output:

```
Available mouths (0-30):
  0: zero         1: one           2: two          3: three
  4: four         5: five          6: six          7: seven
  8: eight        9: nine         10: smile       11: happy-open
 12: happy-closed 13: heart       14: big-surprise 15: small-surprise
 16: tongue-out  17: vamp1        18: vamp2       19: line
 20: confused     21: diagonal    22: sad         23: sad-open
 24: sad-closed   25: ok          26: x           27: interrogation
 28: thunder      29: culito      30: angry
```

### Basic usage

```bash
zowi_cli mouth smile
zowi_cli mouth heart
zowi_cli mouth 10          # same as smile (by ID)
```

### Options

| Option | Description |
|--------|-------------|
| `mouth` | Mouth name or ID (0-30) (positional argument) |
| `-a, --address` | Robot Bluetooth address (overrides paired device) |
| `-t, --timeout` | Timeout waiting for connection (seconds, default `5`) |
| `--backend` | `auto` (registered transport), `bluetooth`, or `usb` |
| `--tty` | Serial TTY for USB (e.g. `/dev/ttyUSB0`) |
| `--baud` | Serial baud rate (default `115200`) |
| `-l, --list` | List available mouths and exit |

### Notes

- The command is sent only once the robot has answered a request (it reboots
  and plays its connection animation right after the link opens, and anything
  sent during that window is swallowed). Expect ~6–12 s per invocation; for
  several commands in a row, use `shell` instead.
- The mouth pattern stays displayed until changed by another `mouth` command or
  a gesture (gestures temporarily override the mouth).
- You can specify the mouth by name (case-insensitive, hyphens accepted) or by
  numeric ID.
- The firmware protocol uses 0-based IDs (0-30); the CLI accepts both names and
  IDs.

## Sing

Play a melody/sound on the robot's buzzer. The robot has a small piezo buzzer
that can play simple tones and melodies.

### Available melodies

| ID | Name | Description |
|----|------|-------------|
| 1 | `connection` | Connection sound |
| 2 | `disconnection` | Disconnection sound |
| 3 | `surprise` | Surprise sound |
| 4 | `oh-oh` | "Oh oh" sound |
| 5 | `oh-oh-2` | "Oh oh" variant 2 |
| 6 | `cuddly` | Cuddly/affectionate sound |
| 7 | `sleeping` | Sleeping/snoring sound |
| 8 | `happy` | Happy sound |
| 9 | `super-happy` | Very happy sound |
| 10 | `happy-short` | Short happy sound |
| 11 | `sad` | Sad sound |
| 12 | `confused` | Confused sound |
| 13 | `fart1` | Fart sound variant 1 |
| 14 | `fart2` | Fart sound variant 2 |
| 15 | `fart3` | Fart sound variant 3 |
| 16 | `mode1` | Mode 1 sound |
| 17 | `mode2` | Mode 2 sound |
| 18 | `mode3` | Mode 3 sound |
| 19 | `button-pushed` | Button pressed sound |

### List available melodies

```bash
zowi_cli sing --list
```

Output:

```
Available melodies (1-19):
  1: connection    2: disconnection  3: surprise      4: oh-oh
  5: oh-oh-2       6: cuddly         7: sleeping      8: happy
  9: super-happy  10: happy-short   11: sad         12: confused
 13: fart1        14: fart2         15: fart3       16: mode1
 17: mode2        18: mode3         19: button-pushed
```

### Basic usage

```bash
zowi_cli sing happy
zowi_cli sing connection
zowi_cli sing 8            # same as happy (by ID)
```

### Options

| Option | Description |
|--------|-------------|
| `melody` | Melody name or ID (1-19) (positional argument) |
| `-a, --address` | Robot Bluetooth address (overrides paired device) |
| `-t, --timeout` | Timeout waiting for connection (seconds, default `5`) |
| `--backend` | `auto` (registered transport), `bluetooth`, or `usb` |
| `--tty` | Serial TTY for USB (e.g. `/dev/ttyUSB0`) |
| `--baud` | Serial baud rate (default `115200`) |
| `-l, --list` | List available melodies and exit |

### Notes

- The command is sent only once the robot has answered a request (it reboots
  and plays its connection animation right after the link opens, and anything
  sent during that window is swallowed). Expect ~6–12 s per invocation; for
  several commands in a row, use `shell` instead.
- Melodies are blocking: the robot plays the full melody before accepting the
  next command.
- You can specify the melody by name (case-insensitive, hyphens accepted) or by
  numeric ID.
- The firmware protocol uses 1-based IDs (1-19); the CLI accepts both names and
  IDs.
- Some melodies (like `fart1`, `fart2`, `fart3`) are meant to be combined with
  gestures for comedic effect.

## Calibrate

Calibrate Zowi's four servo trims (protocol commands `C`/`G`). Each servo —
left leg `YL`, right leg `YR`, left foot `RL`, right foot `RR` — gets a signed
offset (in degrees) added to every commanded angle, compensating for mechanical
misalignment. The robot stores the trims in EEPROM, so they survive power cycles
and are re-applied automatically on every boot.

`calibrate` connects to the paired robot (or the `--address` target) and works in
one of two modes:

- **Interactive wizard** (default, requires a terminal) — mirrors the Android
  app's flow: WARNING → LEGS → FEET → CHECK, sending live `G` commands so the
  robot moves as you adjust.
- **Direct mode** — pass all four trims (`--yl --yr --rl --rr`) to persist them
  with a single `C` command. Useful for scripting/automation.

The wizard first sets the trims stored in the robot to 0 and moves it to the neutral
pose (90°), because the firmware adds its stored trims to every live position; the
robot cannot report its previous trims, so cancelling afterwards leaves them at 0.

Trims are clamped to **±30°**, like the stock Android app. The gait swings the legs
about ±30° around the 90° neutral position, so a larger trim would push it against
the servos' end stops. In direct
mode an out-of-range value is clamped with a warning; the interactive wizard
simply stops at the limit.

A **VICTORY** animation is played after saving, unless skipped with
`--no-victory` (`-N`).

### Options

| Option | Description |
|--------|-------------|
| `-a, --address` | Robot Bluetooth address to override the paired device (or a USB TTY path) |
| `-t, --timeout` | Timeout waiting for connection (seconds, default `5`) |
| `--backend` | `auto` (registered transport), `bluetooth`, or `usb` |
| `--tty` | Serial TTY for USB (e.g. `/dev/ttyUSB0`) |
| `--baud` | Serial baud rate (control firmware uses `115200`) |
| `-N, --no-victory` | Skip the victory animation when calibration is confirmed |
| `--yl` | Left leg trim (direct mode) |
| `--yr` | Right leg trim (direct mode) |
| `--rl` | Left foot trim (direct mode) |
| `--rr` | Right foot trim (direct mode) |

### Interactive wizard

```bash
zowi_cli calibrate
```

Screens, in order:

1. **WARNING** — explains that the servos will be moved and that trims are saved
   permanently. `y` continues, `x` cancels.
2. **LEGS** — adjust `YL` and `YR`; `n` advances to the feet.
3. **FEET** — adjust `RL` and `RR`; `n` advances to the check screen.
4. **CHECK** — `t` test movement, `r` restart, `c` confirm & save.

Key layout while adjusting (LEGS/FEET):

| Key | Action |
|-----|--------|
| `←` / `a` | select the left servo of the pair |
| `→` / `d` | select the right servo of the pair |
| `↑` | increase the selected trim by 10° |
| `↓` | decrease the selected trim by 10° |
| `+` | increase the selected trim by 1° |
| `-` | decrease the selected trim by 1° |
| `n` | next step |
| `x` / `q` / `ESC` / `Ctrl-C` | cancel (trims unchanged) |

Consecutive changes are sent no faster than every 200 ms (the firmware moves
each servo for ~200 ms). Calibration requires a terminal; without one, pass the
four trims for direct mode.

### Direct mode

```bash
zowi_cli calibrate --yl 40 --yr 0 --rl -8 --rr 3 -N
```

Sets and persists the four trims, waits for the robot's EEPROM final ack
(`&&F`), and reports the result:

```
Setting trims: YL=40 YR=0 RL=-8 RR=3
Trims saved to EEPROM.
```

Out-of-range values are clamped:

```
Warning: YR trim 75 clamped to 30 (range -30..30).
```

### Requires a connected robot

`calibrate` needs a reachable robot (paired device or explicit `--address`).
With an empty session it fails cleanly:

```
No paired device found. Run 'connect' first or pass --address.
```

## Shell

Keep a single connection open while sending several commands in sequence.
Unlike the one-shot subcommands — `move`, `gesture`, `mouth`, `sing` connect,
send one command and disconnect per invocation — `shell` pays the connection
cost once, so commands run back-to-back with no reconnect (and no robot reset
cycle) between them. The full design is documented in
[ZOWI_CLI_SHELL.md](ZOWI_CLI_SHELL.md).

`shell` reads command lines from stdin:

- **Interactive** (stdin is a terminal) — a `ZOWI_CLI:<name>` prompt showing
  the robot's name (e.g. `ZOWI_CLI:Rebecowi>`); type commands and `quit` to
  leave.
- **Batch** (stdin is a pipe or file) — reads until EOF; one connection for
  the whole sequence, ideal for scripts.

### Shell commands

| Command | Action |
|---------|--------|
| `move <dir> [cycles] [speed]` | Run `cycles` gait cycles (>= 1, default 1) and stop automatically: any of the 20 firmware movements by name, 2-letter alias or MoveID 1-20 (same catalog as `zowi_cli move --list`); speed `slow`/`medium`/`fast` |
| `gesture <name\|id>` | Play a gesture (same names as `zowi_cli gesture --list`) |
| `mouth <name\|id\|0/1>` | Show a mouth/LED pattern (same names as `zowi_cli mouth --list`), or a raw binary pattern |
| `sing <name\|id>` | Play a melody (same names as `zowi_cli sing --list`) |
| `stop` | Stop the current movement |
| `status` | Show the cached robot identity (name, app ID, battery) |
| `help` | Print the command summary |
| `quit` (`exit`, `q`) | Disconnect and leave |

Name-or-id parsing is identical to the one-shot subcommands. Lines starting
with `#` are comments (handy in scripts); empty lines are ignored. After each
command the shell waits up to 2 s for the firmware's final ack (`&&F`), so the
robot is never flooded. Unknown commands are reported without dropping the
connection.

### Options

| Option | Description |
|--------|-------------|
| `-a, --address` | Robot Bluetooth address to override the paired device (or a USB TTY path) |
| `-t, --timeout` | Timeout waiting for connection (seconds, default `5`) |
| `--backend` | `auto` (registered transport), `bluetooth`, or `usb` |
| `--tty` | Serial TTY for USB (e.g. `/dev/ttyUSB0`) |
| `--baud` | Serial baud rate (control firmware uses `115200`) |

### Interactive session

```bash
zowi_cli shell
```

```
Connecting to B4:9D:0B:32:41:0E...
Connected.
  Name:    Rebecowi
  App ID:  ZOWI_BASE_v2
  Battery: 87%
Type 'help' for the command list, 'quit' to disconnect.
ZOWI_CLI:Rebecowi> gesture happy
Sent: gesture happy
ZOWI_CLI:Rebecowi> mouth heart
Sent: mouth heart
ZOWI_CLI:Rebecowi> quit

Disconnected. Bye!
```

### Batch mode (scripts)

```bash
printf "gesture 3\nmouth 5\nsing 4\n" | zowi_cli shell
zowi_cli shell < sequence.txt
```

Connects once, executes every line, disconnects at EOF. The exit code is `0`
when the session ran (individual unknown commands are reported but do not
abort the batch) and `1` when the connection could not be established.

### Notes

- While the shell holds the connection, the GUI and other CLI commands cannot
  open the robot — only one client can use the channel at a time.
- On connect the shell identifies the robot (name, app ID, battery) and warns
  when the battery is low. Identification is re-requested every 500 ms until
  the robot answers, since a request can be lost while it boots (most visible
  over USB, where the port bounces on open).
- Disconnects while idling at the prompt are noticed on the next command; the
  protocol is request/response, so nothing is expected between commands.
- `status` shows the values cached at connect time; it does not re-poll the
  robot.

## Test Scripts

Shell scripts for testing CLI commands are grouped by transport:
`src/cli/tests/bt/` (Bluetooth) and `src/cli/tests/usb/` (USB). Each folder has a
`run_all.sh` that runs its tests in order. The USB scripts and workflow are
documented in [`docs/tests/ZOWI_CLI_HOWTO.md`](../tests/ZOWI_CLI_HOWTO.md).

### bt/run_all.sh

Runs the Bluetooth tests in order. By default only tests that degrade gracefully
without a robot run; set `ZOWI_BT_FULL=1` (with a robot in range) to run the
connect/rename, control and flashing tests too.

```bash
./src/cli/tests/bt/run_all.sh
ZOWI_BT_FULL=1 ./src/cli/tests/bt/run_all.sh
```

### bt/test_connect_rename.sh

Scans for a Zowi, connects, checks status, renames to "TestZowi", verifies status again, and disconnects.

```bash
./src/cli/tests/bt/test_connect_rename.sh
```

### bt/test_disconnect.sh

Checks if a Zowi is connected and disconnects it, or reports no device.

```bash
./src/cli/tests/bt/test_disconnect.sh
```

### bt/test_restore_factory_firmware.sh

Runs the factory firmware restore flow against the currently paired Zowi and then shows the updated status.

```bash
./src/cli/tests/bt/test_restore_factory_firmware.sh
```

### bt/test_install_alarm.sh

Runs the Robot Alarm firmware install flow against the currently paired Zowi and then shows the updated status.

```bash
./src/cli/tests/bt/test_install_alarm.sh
```

### bt/test_install_adivinawi.sh

Runs the Adivinawi game firmware install flow against the currently paired Zowi and then shows the updated status.

```bash
./src/cli/tests/bt/test_install_adivinawi.sh
```

## Examples

### Full pairing workflow

```bash
# 1. Scan for nearby robots
$ zowi_cli scan
Scanning for 5s...
Zowi [B4:9D:0B:32:41:0E]
1 device(s) found.

# 2. Connect and pair
$ zowi_cli connect B4:9D:0B:32:41:0E
Connecting to B4:9D:0B:32:41:0E...
Connected. Waiting for robot data...

  Name:    Zowi
  App ID:  1
  Battery: 85.0%
  Address: B4:9D:0B:32:41:0E

Pairing saved to session.

# 3. Rename the robot
$ zowi_cli rename MiZowi
Connecting to B4:9D:0B:32:41:0E...
Connected. Sending rename command...
Robot renamed to 'MiZowi'.
Session updated.

# 4. Restore the original firmware if needed
$ zowi_cli restore
Connecting to B4:9D:0B:32:41:0E...
Connection open.
Bootloader mode: skipping battery check and uploading immediately.
Uploading firmware from src/firmware/ZOWI_BASE_v2.hex...
  Progress: 100%
Waiting for the restored firmware to report its app ID...
Factory firmware restored.
  App ID:  ZOWI_BASE_v2
Session updated.

# 5. Verify
$ zowi_cli session list
activeZowiDeviceAddress=B4:9D:0B:32:41:0E
activeZowiName=MiZowi
wizardDismissed=true

# 6. Disconnect when done
$ zowi_cli disconnect
Disconnected from MiZowi [B4:9D:0B:32:41:0E]
Pairing data cleared.
```

### Check if wizard was completed

```bash
$ zowi_cli session get wizardDismissed
false
```

### Reset wizard state

```bash
$ zowi_cli session set wizardDismissed false
OK
```

### Find Zowi and show its address

```bash
$ zowi_cli scan -t 5
Scanning for 5s...
Zowi [B4:9D:0B:32:41:0E]
1 device(s) found.
```

### Debug translations

```bash
$ zowi_cli translate -l es_ES -s "Welcome"
Bienvenido

$ zowi_cli translate -l en_US -s "Welcome"
Welcome
```




## Building

```bash
# Build CLI only (fast, no Qt GUI needed)
./build.sh --cli

# Build everything (GUI + CLI)
./build.sh

# Build CLI with Qt 5
./build.sh -5 --cli
```

The binary is at `build/src/cli/zowi_cli`.

## GUI and CLI: what each covers

The GUI is for students and classroom use. The CLI is for administrators and
technicians. The table shows which interface offers each capability.

Both interfaces have specific diagnostic commands. The GUI gathers them into one
view (the DEV panel, `DEV_MODE=1` or Ctrl+D), with connection, battery, App ID,
session and a live log. The CLI answers each question with its own command
(`status`, `session list`, `config list`, `ports`, `ranking list`,
`achievements list`) and does not gather them into one view or give access to the
log.

| Area | GUI | CLI |
|------|-----|-----|
| Find, pair and forget a robot | Yes (wizard, Settings) | Yes (`scan`, `connect`, `disconnect`) |
| Connection status | Status bar and Settings, including the internal situation (Demo, Unregistered, Connecting, Connected, Disconnected, TransportLost) | `status` (name, App ID, battery, address) |
| Registered transport (Bluetooth or USB) | Status bar | Used by default, not shown |
| Battery and low-battery warning | Yes | Yes (`--force-low-battery`) |
| USB serial ports | Detected automatically when pairing | `ports` |
| Movement, gestures, mouths, melodies | Yes (pad) | Yes (`move`, `gesture`, `mouth`, `sing`, `control`) |
| Servo calibration | Yes | Yes (`calibrate`) |
| Firmware restore and project firmware (Alarm, Adivinawi) | Yes | Yes (`restore`, `alarm`, `adivinawi`) |
| Timeline, games, mouth editor | Yes | No (teaching features) |
| Session data | Read-only, DEV panel | `session list`, `get`, `set`, `clear` |
| Ranking | Local and world ranking | Local ranking only (`ranking`) |
| Achievements | Yes | `achievements` |
| Configuration | Status bar shows which config files are in use | `config list` and `get` (values only) |
| Check for updates | Yes (Settings) | No (`--version` shows only the version) |
| Diagnostic panel and log | DEV panel (`DEV_MODE=1` or Ctrl+D), with a live log | No |

## Planned diagnostic commands

These commands are **planned, not implemented**. The CLI already has the diagnostic commands listed
above, `config sources` (see [Config](#config)) and `doctor` (see [Doctor](#doctor)).

| Command | Purpose | Priority |
|---------|---------|----------|

Out of scope for now: timeline, games, dice and the mouth editor (teaching
features), and online ranking from the CLI (only `doctor --network` would need it).

Open questions before implementing:

- **Who does support at the school?** Teachers, an administrator or an external
  technician. This decides how much output must be readable without a terminal.
- ~~Should `doctor` repair or only report?~~ **Decided: only reports.** It prints the
  exact command to run (for example, adding the user to `dialout`) and never runs it.
- **Diagnostic bundle?** (Pending, undecided.) A command that packs logs, the
  config without personal data and the `doctor` output in one file to attach to a
  bug report.

## Future: Projects CLI commands (planned)

The Projects system (see [PROJECTS_HOWTO.md](PROJECTS_HOWTO.md)) adds educational projects with quizzes and persistence. Already done: `projects unblock` and `projects quiz-wait` (see [Projects (admin)](#projects-admin)). The rest of the CLI integration is planned:

| Command | Description |
|---------|-------------|
| `zowi_cli project list` | List all projects with completion status |
| `zowi_cli project show <id>` | Show project details (title, description, questions) |
| `zowi_cli project reset <id>` | Reset completion + blockade for a project |
| `zowi_cli project prefs` | Show/set preferences (blockade duration, achievements toggle, quiz enabled) |

These would use the core `ProjectsStore` and `ProjectsPreferencesStore` directly (no Qt), similar to how `cli_commands.cpp` uses `SessionStore` and `ConfigStore`. The `projects_preferences.json` file is already compatible with CLI access since it uses the same config dir resolution as `SessionStore`.