# Otto support — Feasibility & options

How to drive **Otto DIY** robots (Arduino Nano based) from our software.
Nothing is decided yet; this document compares three paths:

1. **A separate app, `OttoDesktop`** (new repo, SPP + BLE + USB, official
   firmware plus our own fork): the first sections, from
   [Feasibility summary](#feasibility-summary) to
   [Risks & open items](#risks--open-items).
2. **ZowiDesktop drives an Otto that keeps its official firmware**:
   [Adapting ZowiDesktop to Otto](#adapting-zowidesktop-to-otto-official-firmware-kept).
3. **The Otto gets the Zowi firmware, and ZowiDesktop adapts to it**:
   [Flashing the Zowi firmware on the Otto](#alternative-flashing-the-zowi-firmware-on-the-otto).

Paths 2 and 3 match the open `PLANNING.md` item "Adapt the software to
other robots" and keep a single app.

## Table of contents

- [Feasibility summary](#feasibility-summary)
- [Otto vs. Zowi protocol differences](#otto-vs-zowi-protocol-differences)
- [Firmware strategy & detection](#firmware-strategy--detection)
- [Core (Qt-free, `otto::` namespace)](#core-qt-free-otto-namespace)
- [Backends](#backends)
- [GUI v1 screens](#gui-v1-screens)
- [Configuration & session keys](#configuration--session-keys)
- [Risks & open items](#risks--open-items)
- [Adapting ZowiDesktop to Otto (official firmware kept)](#adapting-zowidesktop-to-otto-official-firmware-kept)
- [Alternative: flashing the Zowi firmware on the Otto](#alternative-flashing-the-zowi-firmware-on-the-otto)
- [Effort estimate](#effort-estimate)
- [References](#references)

---

## Feasibility summary

Yes, feasible — because **Otto and Zowi share
a common ancestor and (almost) the same wire protocol**. The official app
firmware (`OttoDIYLib` examples/`Otto_APP.ino`, v13) speaks the same ASCII
command set as Zowi: `S L T M H K C G` with `&&A%%` / `&&F%%` ACKs, the same
MoveIDs 1–20, gesture IDs 1–13 and melody IDs 1–19. ZowiDesktop's Qt-free core
(command builders, message parser, `MovementSequencer`) ports over almost
as-is; the deltas are the 8x8 mouth payload, missing sensor/name commands,
arms, and a serial-stream quirk (below).

## Otto vs. Zowi protocol differences

| Aspect | Zowi | Otto (official app firmware v13) |
|---|---|---|
| Mouth command `L` | 32-bit pattern, 6x5 matrix | **64-bit binary pattern, 8x8 MAX7219** (`strtoul(arg, 2)`) |
| Predefined mouths | 31 (6x5) | ~30 (8x8) in `Otto_mouths.h`, same names (smile, happyOpen...) |
| Movements `M` | IDs 1–20 | IDs 1–20, identical mapping |
| Gestures `H` | 1–13 | 1–13, identical order |
| Melodies `K` | 1–19 | 1–19, identical order (`S_connection`...`S_buttonPushed`) |
| Buzzer `T` | freq + ms | identical |
| Trims `C` / raw servos `G` | 4 servos | 4 servos, identical |
| Sensors `D`/`N`, battery `B`, name `E`/`R`/`I` | present | **absent** in official firmware |
| Arms | n/a | **absent** (4-servo firmware); humanoid variant exists only as library API (`Otto9Humanoid`, 6 servos, arms on pins 6/7) |
| ACK streams | same stream as commands | **quirk**: commands read only from BT SoftwareSerial (9600); ACKs printed only to USB `Serial` |
| Unknown commands | ignored | **default handler = receiveStop** (sends `&&A%%&&F%%` and homes) |

## Firmware strategy & detection

Two supported firmwares, detected at connect time:

- **Official `Otto_APP.ino` v13** (no flashing needed): full mouth/gesture/
  melody/movement/calibration control **over BT only**; no arms; no ACKs on
  the command stream, so sequencing uses **estimated durations** (the `T`
  parameter of each move gives its length) instead of `A`/`F` handshakes.
  USB is ACK-only (cannot drive the robot).
- **OttoDesktop fork** (flashed once over USB, lives in `firmware/` or its own
  repo): reads commands from **both** streams, prints ACKs to **both**, adds
  arm servos (pins 6/7) with extended MoveIDs (21+), a capabilities command
  `V` answering `&&V <flags>%%` (bits: arms, mouth, ultrasonic...), and
  optionally Zowi-style `D`/`N`/`B` sensor/battery queries.

**Detection handshake**: send `V` right after connect and wait briefly:
- `&&V <flags>%%` → fork (full feature set, ACK-based sequencing).
- `&&A%%&&F%%` (the official default handler firing `receiveStop`) → official
  firmware (degraded mode; probe is idle-safe because it only homes/stops).
- Nothing (USB + official) → USB cannot control; guide the user to BT or to
  flash the fork.

Capability flags and the user's `hasMouth` / `hasArms` toggles gate UI:
mouth screens hidden when no matrix, arm pad/calibration columns hidden when
no arms or official firmware.

## Core (Qt-free, `otto::` namespace)

- Port of Zowi core: `robot_commands` (identical ASCII builders; `L` payload
  widened to `unsigned long long` 64-bit), `message_parser` (`&&...%%`
  framer, plus `V` capabilities frame), `MovementSequencer` with two modes:
  **ACK mode** (fork) and **estimated-duration mode** (official).
- Mouth pattern table: 8x8 presets ported from `Otto_mouths.h` (64-bit),
  kept in sync with a verify script like `scripts/verify_arduino_mirrors.sh`.
- Situation state machine (Connected/Disconnected/TransportLost + transport
  bt/usb/ble), session/config stores, `TranslationEngine` — copied & trimmed.
- `ctest` suites for the 64-bit `L` builder, parser and capabilities decode.

## Backends

- **SPP classic** (HC-05/HC-06): Zowi's `bt_qt` backend reused as-is; baud
  9600 default, configurable (some modules ship at 57600).
- **BLE** (HM-10-style serial modules): new GATT backend
  (`QLowEnergyController`, write + notify), same design as the mBot plan;
  UUIDs configurable until confirmed on hardware.
- **USB serial**: Zowi's `bt_serial` backend reused; with official firmware
  it is receive-only (ACKs), with the fork it is full-duplex.
- Shared `BluetoothApi`-style abstraction so the controller stays
  transport-agnostic.

## GUI v1 screens

- **Splash** → **Welcome/Scan**: SPP + BLE discovery and USB port probe; no
  rename wizard (no `E`/`R` commands; identity = BT name).
- **Home**: robot-gated tile grid.
- **PadScreen**: the 20 movements (hold-to-repeat like Zowi's pad) + speed
  selector; arms pad section when `hasArms` && fork.
- **GestureScreen**: 13 gestures.
- **MouthScreen (8x8 player)**: ~30 presets from `Otto_mouths.h`.
- **MouthEditorScreen (8x8)**: Zowi's 6x5 editor parameterized to an 8x8 grid
  (64-bit pattern, live `L` updates).
- **SoundScreen**: 19 melodies (`K`) + piano via `T` (reuses the
  `docs/project/EXTRA_SOUNDS.md` PianoScreen design).
- **CalibrationScreen**: trims for 4 servos (6 with arms), `C`/`G` commands.
- **SettingsScreen**: connection/transport status, detected firmware +
  capabilities, `hasMouth` / `hasArms` toggles, forget device.

## Configuration & session keys

- Session: `activeOttoDeviceAddress`, `activeOttoName`,
  `activeOttoTransport` (bt/usb/ble), plus preferences
  `ottoHasMouth`, `ottoHasArms`, `ottoFirmware` (auto/official/fork),
  `ottoBaudRate`.
- i18n contexts per QML file name, 5 locales from day one.

## Risks & open items

- Official firmware's **default handler stops the robot on any unknown
  command**: capability probes must be idle-safe (`V` only right after
  connect or when rest state is known).
- **Baud rate variance** per BT module (9600 vs 57600): expose in settings,
  auto-retry connect at both.
- **MAX7219 orientation** is a compile-time `#define` in firmware (1–4):
  document; editor preview cannot fix a mis-oriented matrix at runtime.
- `delay(30)` inside `sendAck()`/`sendFinalAck()` caps sequencer cadence in
  ACK mode; the fork should drop or shorten it.
- SoftwareSerial reliability at >9600 baud on AVR: keep 9600 as default.
- Arms protocol (moveIds 21+, pins 6/7) is our own extension: document it in
  `docs/` and keep the fork's diff minimal against `Otto_APP.ino` v13.

## Adapting ZowiDesktop to Otto (official firmware kept)

The plan above builds a separate app (`OttoDesktop`) with its own firmware
fork. This section looks at the other direction, which is the open
`PLANNING.md` item "Adapt the software to other robots": **ZowiDesktop
itself learns to drive an Otto**, and the robot **keeps the firmware it
already has** (official `Otto_APP.ino` v13, nothing is flashed). The app
accepts that an Otto can do less than a Zowi and hides or adapts whatever
the firmware cannot support.

### What the official firmware gives us

From the protocol table above, the official firmware gives us the following:

| Feature | Zowi | Otto (official firmware) | Consequence in ZowiDesktop |
|---|---|---|---|
| Movements `M` 1–20, gestures `H` 1–13, melodies `K` 1–19, buzzer `T` | yes | yes, same IDs | Pad, Gestures, Sounds, piano work unchanged |
| Trims `C`, raw servos `G` | yes | yes | Calibration works |
| Mouth `L` | 6x5, 32-bit | 8x8, 64-bit, and only if a MAX7219 is fitted | Different presets and editor, or hidden |
| `E` / `R` / `I` (name, rename, app ID) | yes | **no** | No identity check, no rename, no "which firmware" |
| `B` battery, `D` distance, `N` noise | yes | **no** | No battery bar or low-battery warning, no sensor features |
| `&&A` / `&&F` acks to the app | same stream | **USB only**, commands **BT only** | Over BT the app gets no answers at all |
| Unknown command | ignored | runs `receiveStop` (homes the robot) | Never send Zowi-only commands to an Otto |

The last two rows set the design: **over Bluetooth the link is send-only**
(the app talks, the robot never answers), and **over USB the robot cannot be
driven** (it only prints acks). So an Otto with the official firmware is
driven **over Bluetooth, without feedback**, and USB is only useful later
for flashing.

### Changes by layer

**1. A robot profile (core).** Add a `RobotKind` (`Zowi`, `Otto`) and a
`RobotCapabilities` struct (`hasName`, `hasAppId`, `hasBattery`,
`hasSensors`, `hasAcks`, `mouth` = none / 6x5 / 8x8, `canDriveOverUsb`),
filled from the kind and, for Otto, from user settings (mouth fitted or
not). Everything below asks the capabilities, never the kind, so a later
Otto fork or another robot is just another profile. It is stored in the
session (`activeRobotKind`, beside `activeZowiTransport`) and exposed to QML
and the CLI.

**2. Commands (core, `robot_commands`).** Keep the shared builders. Add a
64-bit mouth builder (`L` with a 64-character binary string) and the 8x8
preset table from `Otto_mouths.h`, with a mirror check like
`scripts/verify_arduino_mirrors.sh`. Add a guard that refuses to send
`E`, `R`, `I`, `B`, `D` or `N` to an Otto, because the default handler would
stop and home it.

**3. Timing without acks (core, `MovementSequencer`, `TimelinePlayer`).**
The sequencer today waits for `&&A` and counts `&&F`. Add an
**estimated-duration mode**: N cycles of a movement last about N × T ms (T
is part of the `M` command), so the driver sends `M`, waits N × T plus a
margin, then sends `S`. The Timeline game, the Pad's "N repetitions" and
projects use the same mode. Results are less exact (a cycle may be cut
short or run slightly long), and that is accepted.

**4. Connection and situation (core `ConnectionController`, `RobotLink`,
`connection_rules`).** This is the biggest change, because today "connected"
means "the robot answered":
- With no answers, the link counts as connected **when the Bluetooth socket
  opens** (a new situation, or a flag such as `Connected (no feedback)`).
  "Robot switched off" is only noticed when the socket drops.
- **Identity:** no `E`/`I` and no USB identity check. The robot is
  identified by its **Bluetooth address and device name** (for example
  `Otto_xxxx`). The name shown in the app is a local nickname saved in the
  session, not on the robot.
- **Polling:** turn off the name, app ID and battery polls for Otto.
- **Transport:** registration is Bluetooth only. If the user plugs the Otto
  in over USB, the app says it can only be driven over Bluetooth (it does
  not register it). `TRANSPORT_HOWTO.md` gets an Otto column.
- **Baud rate:** the BT module usually runs at 9600 (some at 57600). It
  matters only for serial-over-BT on some platforms, and it is a setting.

**5. Detection and registration (GUI wizard, CLI).** Because the official
firmware cannot say "I am an Otto", the robot type is **chosen by the user**
in the wizard ("Which robot do you have? Zowi / Otto"), with a hint from
the BT name (`Otto*` preselects Otto). A Zowi that answers `&&I` is still
detected as before. The rename step (`WizardRenameScreen`) is skipped for
Otto, or turned into "give it a nickname", saved only in the app.

**6. Screens (GUI).** Each screen checks the capabilities:
- **Pad, Gestures, Sounds, Calibration:** unchanged.
- **Mouths / Mouths Editor:** 8x8 version when `mouth = 8x8`, hidden when
  the Otto has no matrix (a Settings toggle "my Otto has a mouth").
- **Status bar / battery:** hide the battery and the low-battery notice; the
  connection icon shows "sending, no answers".
- **Settings:** shows the robot type, the "has a mouth" toggle and
  "forget"; no rename and no firmware restore. Restoring would replace the
  Otto firmware with Zowi's, which the premise excludes, so the button is
  hidden, or kept as an advanced option with a clear warning.
- **Games and projects:** the ones that need sensors or a reply from the
  robot (distance, noise, name, or any "wait until the robot finishes")
  are hidden or marked "Zowi only". Timeline uses the timed mode. Each
  project gets a `robots` field (`["zowi"]`, `["zowi","otto"]`) so the list
  only shows the ones that work.
- **Texts for kids:** one friendly message explaining that Otto cannot
  answer back, so some games are only for Zowi. No blame, no jargon.

**7. Achievements.** Achievements that need something Otto lacks (battery,
sensors, rename, a game hidden for Otto) are skipped or count as "not
available", so a kid with an Otto can still reach 100 % of what is
available. When `achievements_lock_content` is on, the content an Otto
cannot use must not stay locked forever.

**8. CLI.** `zowi_cli` gets `--robot otto` (or reads `activeRobotKind`).
`status` says "no feedback" instead of reading name and battery; `rename`,
`battery`, `restore` and sensor commands refuse with a clear message;
movements use the timed mode. `doctor` reports the robot type.

**9. Config, i18n, tests.** New keys (`otto_enabled` as a master switch,
`otto_default_baud`, `otto_has_mouth`) in `src/config.json`, in sorted
order and documented in `CONFIG_HOWTO.md`; new texts in the five locale
files; core tests for the 64-bit `L` builder, the guard against Zowi-only
commands, the timed sequencer mode and the new connection rules.

### Known limits that stay

- No proof the robot is on or received a command; a lost BT packet is
  silent.
- No battery warning, no name stored on the robot, no sensors.
- Movement counts and Timeline timing are approximate.
- An Otto with a 6-servo humanoid body is driven as a 4-servo Otto (the
  official app firmware has no arm commands).

If these limits turn out to be too strong in class, the next step is the
firmware fork described above (both streams, acks, `V`, sensors), and the
same capability profile simply gets more flags.

### Suggested order

1. Robot profile, capability struct and the guard against Zowi-only commands (core + tests).
2. Timed sequencer mode (core + tests).
3. Connection without answers over BT, situation and session keys.
4. Wizard robot choice, Settings, hiding battery and rename.
5. Pad, Gestures, Sounds and Calibration tested on a real Otto.
6. 8x8 mouths (player, then editor).
7. Games, projects and achievements filtered by capability.
8. CLI, config keys, translations and docs.

Rough size: **2–3 weeks**, most of it in steps 3, 4 and 7, which touch the
shared connection logic and need retesting with real Zowis.

## Alternative: flashing the Zowi firmware on the Otto

Here the robot changes instead of the app: the Otto gets a Zowi firmware,
so it **speaks the full Zowi protocol** (name, app ID, battery, acks, over
both USB and Bluetooth), and ZowiDesktop needs far fewer changes.

### What a real test showed (December 2026)

An Otto with an old Arduino Nano was flashed with the stock
`ZOWI_BASE_v2.hex` using `zowi_cli restore --backend usb --baud 57600`
(script `scripts/flash_nano.sh`):

- **Flashing works.** The Nano has the same chip as the Zowi board
  (ATmega328P, signature `0x1e950f`). The only difference is the
  bootloader speed: **57600** on old Nanos, **115200** on the Zowi/UNO
  bootloader and on new Nanos. The script tries both.
- **The robot boots and talks.** Over USB it sends `&&E` (a blank name: the
  EEPROM is all `0xFF`), `&&I ZOWI_BASE_v2` and `&&B 0.00`.
- **It never listens.** `R` (rename), `E` and `I` get no reply. The cause is
  in the firmware: `setup()` calls `ZowiLowBatteryAlarm()`, and the Otto has
  no battery reader on `A7`, so the level reads 0. Below 45 it loops forever
  (beeping) **until a button on pin 6 or 7 is pressed**, and the Otto has
  no buttons there. `loop()`, where commands are read, is never reached.
  Briefly tying D6 to 5V gets it out of the loop by hand.

### Hardware differences that matter

| Part | Zowi board | Typical Otto | Effect of the stock Zowi firmware |
|---|---|---|---|
| MCU | ATmega328P | ATmega328P (Nano) | Same; only the bootloader baud differs |
| Leg servos | YL 2, YR 3, RL 4, RR 5 | Usually 2, 3, 4, 5 | Should work; the order must be checked on each Otto model (a swapped pair mirrors the moves) and fixed with trims or the pin defines |
| Battery reader | `A7` (`BatReader`) | none | Reads 0 → stuck in the low-battery alarm at boot |
| Buttons | pins 6 and 7 | none (6/7 may hold the arm servos on a humanoid Otto) | No way to leave the alarm; with arms, a servo signal could look like a button press |
| Mouth | 6x5 matrix through a shift register (`LedMatrix`) | 8x8 MAX7219 on A1–A3, or none | Mouth commands do nothing on the Otto matrix |
| Buzzer | pin 10 | pin 13 on most Ottos | No sound unless the pin is changed |
| Ultrasonic | trig 8, echo 9 | trig 8, echo 9 on most Ottos | Distance should work |
| Noise sensor | `A6` | none | `N` returns noise from a floating pin |
| Bluetooth | module on the hardware serial | HC-05/06 on a SoftwareSerial pair on many shields | Over BT the robot may hear nothing, so USB is the reliable transport |

### Firmware changes needed (in `zowiLibs`)

The stock `ZOWI_BASE_v2.hex` cannot run on an Otto as it is. A small
**Otto variant** of the Zowi firmware is needed, for example
`ZOWI_OTTO_v1`, built from the same sources with:

1. **No low-battery lockout without a battery reader:** skip
   `ZowiLowBatteryAlarm()` when the reading is 0 (or with a compile flag), and
   send `&&B` with a value the app recognises as "no battery".
2. **Buzzer pin** set to the Otto's (13), and the servo pins checked
   against the Otto model.
3. **Buttons on 6/7 disabled** (no interrupts) when they are not fitted,
   so floating pins or arm servos do not trigger mode changes.
4. **Optional 8x8 mouth:** a MAX7219 driver behind the same `L` command,
   mapping the 6x5 Zowi pattern into the 8x8 grid, so the app's mouths keep
   working unchanged.
5. **Its own app ID** (`ZOWI_OTTO_v1`), so the app can tell it apart from a
   real Zowi.
6. **Name on first boot:** write the factory name (`#`) when the EEPROM
   is blank (`0xFF`), as a Zowi straight from the factory has.

The firmware stays a Zowi firmware: the same command set, the same acks
and the same IDs. `scripts/sync_firmware_from_zowiLibs.sh` brings the new
HEX into `src/firmware/` like the others.

### ZowiDesktop changes

Since the robot now speaks Zowi, most of the app works as it is: name,
rename, app ID, acks, the `MovementSequencer`, Timeline, projects, games and
achievements. What is left:

- **Firmware restore / flashing:** know the second HEX and the two
  bootloader speeds. `restore` should try 115200 and then 57600 by itself
  (today `--baud` must be given), and offer "Zowi" or "Otto" firmware, or
  pick it from the detected app ID. After flashing, the check that waits for
  the app ID must listen at the **firmware** speed (115200), not the
  bootloader speed; today it times out even when the upload worked.
- **App ID awareness:** accept `ZOWI_OTTO_v1` as a valid robot and
  build capabilities from it, as in the profile idea of the previous
  section: battery, noise sensor, and mouth shown or hidden.
- **Battery:** hide the battery bar and the low-battery warnings when the
  firmware reports "no battery", instead of showing 0 % and warning forever.
- **Mouths:** nothing, if the firmware maps 6x5 onto the 8x8 matrix; hidden
  if the Otto has no matrix.
- **Noise:** hide anything that depends on `N`, since the Otto has no
  noise sensor.
- **Blank name:** already handled (a blank EEPROM name no longer counts as
  a different robot in the USB identity check). The wizard should treat it
  like the start-up names `#`/`$` and ask for a name.
- **Transport:** USB is the safe default. Bluetooth works only if the Otto
  wires its BT module to the hardware serial pins.
- **Docs and texts:** a short "Using an Otto" guide (flashing, trims,
  limits) and kid-friendly texts that explain why some features are off.

### Comparison with keeping the official firmware

| | Official Otto firmware (previous section) | Zowi firmware on the Otto (this section) |
|---|---|---|
| Robot changes | none | one flash over USB, can be undone by flashing the Otto firmware back |
| Firmware work | none | a small variant in `zowiLibs` |
| App changes | large: no answers, timed moves, BT only, new connection logic | small: second HEX, app ID, hide battery/noise |
| Feedback (acks, name, identity) | none | full |
| Transport | Bluetooth only | USB (and BT if wired to the hardware serial) |
| Mouth | 64-bit 8x8 support in the app | mapped in the firmware |
| Risk | approximate timing, silent failures | Otto models with different pins or shields |
| Rough size | 2–3 weeks | about 1 week (firmware 2–3 days, app 2–3 days, tests on real Ottos) |

This path gives an Otto almost the full ZowiDesktop experience for much
less work. The cost is that the Otto stops running its own firmware, so
the official Otto apps will not drive it until it is flashed back.

## Effort estimate

Roughly **1.5–2 weeks**:

| Chunk | Days |
|---|---|
| Core port (64-bit mouths, capabilities, dual sequencer mode) + tests | 1 |
| SPP + USB backend reuse/config | 0.5 |
| BLE GATT backend | 2–3 |
| Firmware fork (dual stream, arms, `V`, sensors) | 1–2 |
| GUI screens (incl. 8x8 editor/player) + i18n | 3–4 |
| Packaging, CI, docs | 1 |

## References

- `OttoDIY/OttoDIYLib` (GitHub): `examples/Otto_APP/Otto_APP.ino` (protocol
  source of truth, v13), `src/Otto_mouths.h` (8x8 presets),
  `src/Otto_gestures.h`, `src/Otto_sounds.h`, `Otto9Humanoid` (arms pins).
- OttoDIY hardware: Arduino Nano + Nano I/O shield, 4–6 servos, buzzer pin 13,
  MAX7219 8x8 matrix on DIN=A3/CS=A2/CLK=A1, HC-05/HC-06 or BLE serial module.
- ZowiDesktop repo as architectural template; `MBOT_DESKTOP.md` and
  `docs/project/EXTRA_SOUNDS.md` for shared design decisions (BLE backend,
  PianoScreen).
