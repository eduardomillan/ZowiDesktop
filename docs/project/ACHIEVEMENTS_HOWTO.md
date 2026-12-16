# Achievements — How To

> How the achievements layer works: the 28 achievements, how each one is earned,
> what it locks, how to switch it on or off, where the progress is stored and how
> to inspect or reset it. Ported from the Android app (ZowiAppReborn).

## Table of Contents

- [Status](#status)
- [Model](#model)
- [Original achievements and the ones added here](#original-achievements-and-the-ones-added-here)
- [How each achievement is earned](#how-each-achievement-is-earned)
- [What achievements lock](#what-achievements-lock)
- [GUI flow](#gui-flow)
- [Configuration (turning the layer on or off)](#configuration-turning-the-layer-on-or-off)
- [Storage, reset and the command line](#storage-reset-and-the-command-line)
- [Tests](#tests)

---

## Status

| Part | Status |
|------|--------|
| Core: catalog, store, unlock rules (`zowi::AchievementsStore`) | ✅ Implemented |
| GUI: `Achievements` controller, collection screen, unlock notice, locked content, Settings reset | ✅ Implemented |
| Command line: `zowi_cli achievements list / unlock / reset` | ✅ Implemented |
| Switches in `config.json` (whole layer, locking, notice, robot celebration, days, easter egg) | ✅ Implemented |

## Model

- **28 achievements** in four kinds, in this order: *movements* (`crusaito`,
  `flapping`, `shake_leg`, `tip_toe`, `jitter`, `ascending_turn`, `swing`),
  *animations* (`super_happy`, `sleepy`, `fart`, `confused`, `in_love`, `angry`,
  `anxious`, `magic`, `wave`), *games* (`mouths_editor`, `top_student`, `mouth_artist`,
  `choreographer`, `memory_elephant`, `podium`) and *robot* (`hello`, `new_name`,
  `both_ways`, `new_brain`, `calibrated`, `dj`). The collection screen lists the
  sections as Robot, Movements, Animations, Games.
- All start locked (the Android app opened `ascending_turn`; here it is earned by dancing, see below).
- Unlocking is permanent until the user deletes the achievements. Unlocking one
  that is already open does nothing, and an unknown id is ignored.
- Each one has a badge (`images/android/<id>_badge.png`, a padlock while locked), a
  title, a description and a "how to unlock" text, all translated
  (`"AchievementsScreen.qml"` context).

## Original achievements and the ones added here

The layer comes from the Android app (ZowiAppReborn), which had **17 achievements**.
This application keeps all of them and adds **11 more**, for 28 in total.

**From the original app (17):**

| Kind | Achievements |
|------|--------------|
| Movements (7) | `crusaito`, `flapping`, `shake_leg`, `tip_toe`, `jitter`, `ascending_turn`, `swing` |
| Animations (9) | `super_happy`, `sleepy`, `fart`, `confused`, `in_love`, `angry`, `anxious`, `magic`, `wave` |
| Games (1) | `mouths_editor` |

One of them works differently here: the Android app had `ascending_turn` ("Classical
ballet") **unlocked from the start**; in this application it starts locked and is earned by
dancing (a Timeline sequence with several different movements). Anyone who already had it
saved keeps it.

**Added in this application (11):**

| Kind | Achievements | Added in |
|------|--------------|----------|
| Robot | `calibrated` | 0.11.3 |
| Robot | `hello`, `new_name`, `both_ways`, `new_brain`, `dj` | 0.12.0 |
| Games | `top_student`, `mouth_artist`, `choreographer`, `memory_elephant`, `podium` | 0.12.0 |

The *robot* kind and the world-ranking achievement (`podium`) do not exist in the original
app; none of the added ones locks content (see [What achievements lock](#what-achievements-lock)).

## How each achievement is earned

The rules are pure functions in the core (`achievements.h`) and are unit-tested.

| Achievement | Rule |
|-------------|------|
| `crusaito` | Open the app a **second time** (from the second launch on). |
| `fart` | Open the app on **4 different days** (`achievements_days_of_use`). |
| `shake_leg` | Visit the **Gamepad** and the **Timeline** at least once: the first visit of the second one unlocks it. |
| `anxious` | Play a **Timeline** sequence of **15 or more** chips all the way to the end. |
| `in_love` | Reach **12 points** in **Memory** (Zowi says: sequence length − 1). |
| `mouths_editor` | Reach **level 8** in **Draw the mouths** (score ≥ 7). It also opens the Mouths Editor tile. |
| `flapping`, `swing`, `jitter`, `confused`, `sleepy`, `magic`, `wave`, `angry`, `super_happy`, `tip_toe` | **Pass the quiz** of the project that awards it (`achievement_id` in `projects/<id>/project.json`). |
| `ascending_turn` ("Classical ballet") | Play a **Timeline** sequence all the way through with **3 or more different movements** (`AchievementRules::danceMovements`). Animations and mouths do not count. |
| `calibrated` ("Balancing act") | **Save a calibration** for the first time (after the "Zowi is calibrated" celebration; later ones do nothing). Kind: *robot*. |
| `hello` ("Hello, Zowi!") | **Connect to a robot** for the first time (any connection, USB or Bluetooth; also earned by someone who already had a registered Zowi, at the next connection). |
| `new_name` ("A new name") | **Rename the robot and see it confirmed**: the rename screen (wizard or Settings) records it when the robot answers with the new name. A USB rename that is kept without confirmation and keeping the same name do not count. |
| `both_ways` ("With and without a cable") | **Connect over USB and over Bluetooth**, each at least once (the app remembers the first connection over each transport; `AchievementsController::onRobotConnectionChanged`). |
| `new_brain` ("A new brain") | **Install a project firmware** on the robot correctly (the install button of a project, not the Settings restore). |
| `top_student` ("Top of the class") | **Pass every project quiz**: all the achievements that projects award are unlocked (`AchievementRules` has no threshold: the list comes from `projects/*/project.json`, ignoring ids that are not in the catalog). Checked after each quiz. Note that the hidden easter egg also unlocks it. |
| `mouth_artist` ("Mouth artist") | Send **10 different mouths** to the robot (mouth picker or Mouths Editor, only while connected). Different = different command; the Mouths Editor sends one on every change of the drawing, so drawing counts. |
| `choreographer` ("Choreographer") | Play a **Timeline** sequence all the way through that uses the **three kinds** of item: a movement, an animation and a mouth (`timelineItemKinds`). |
| `memory_elephant` ("Elephant memory") | Reach **20 points** in **Memory** (`in_love` needs 12). |
| `podium` ("On the podium") | After sharing a score to the **world ranking**, the server says the player is in the **top 3**. Only possible when the world ranking is available. |
| `dj` ("DJ Zowi") | Play **10 different sounds** from the Sounds screen (only while connected). |

The numbers in this table are the defaults: every threshold can be changed in `config.json`
(see [Configuration](#configuration-turning-the-layer-on-or-off)). The counters of different mouths and sounds are kept
in the achievements file (`distinct_mouths_sent`, `distinct_sounds_played`) and cleared by the reset.

The game thresholds are the ones of the games' own configuration
(`ZowiDiceConfig::achievementThreshold`, `MouthsGameConfig::achievementLevelThreshold`),
so the rule and the game never disagree. A project whose `achievement_id` is not one
of the 28 (for example the "mouth" project) simply awards nothing.

An easter egg from the original unlocks everything: on the achievements screen press
the three hidden corner areas in order — **bottom-left, top-right, top-left**.

## What achievements lock

All of it follows `Ctrl+Shift+L` (available when the system file sets `achievements_allow_shortcuts`): switching the locking off opens every locked element at once, switching it on locks them again, with no restart.

Only while the layer **locks content** (`achievements_lock_content`):

- The five gamepad movement buttons — **Shake leg, Jitter, Swing, Flapping and
  Crusaito** — are greyed out and do nothing until their achievement is earned.
  Pressing one shows how to unlock it.
  The Timeline's movement picker locks the same five, and the keyboard keys `T` (tiptoe swing, `tip_toe`) and `3`
  (ascending turn, `ascending_turn`) are locked too.
- Nine of the **gestures** (animations) of the Gamepad and of the Timeline picker — Super happy (`super_happy`), Sleeping (`sleepy`), Fart (`fart`), Confused (`confused`), Love (`in_love`), Angry (`angry`), Fretful (`anxious`), Magic (`magic`) and Wave (`wave`). Happy, Sad, Victory and Fail are always available (as in the Android app).
- The **Mouths Editor** tile on the home screen stays greyed out until `mouths_editor`.
- The **projects** open one after another (`projects_progressive_unlock`, on by default): each needs the quiz of the previous one in `projects/index.json` to be passed (`zowi::blockingProject`); with nothing passed only the first is open, and a quiz passed out of order does not open its own project. A locked tile says which quiz comes first. Deleting the achievements (Settings) also clears the stars of the projects, so this chain starts again.

Every locked button or tile shows the "not allowed" cursor on hover (like the locked Mouths Editor tile) and is dimmed (40 %) and shows a padlock emoticon 🔒 over it, not dimmed (`LockBadge`: centred, 50 % of its size, scales with the window).

With locking off (or the layer off) everything is available from the start, as before
the layer existed.

## GUI flow

- **Home screen:** the Achievements button (next to Ranking) opens the collection;
  hidden when the layer is off. The app start is logged once per launch, once the Home
  screen is up (`Achievements.appStarted()`).
- **Collection screen** (`AchievementsScreen.qml`, see `screens/SCREEN_ACHIEVEMENTS.md`):
  the three groups with every badge, title, description and, while locked, how to get it.
- **Unlock notice:** a dialog "You have unlocked: …" with the badge (`AchievementUnlockDialog.qml`,
  owned by `main.qml`); several unlocks at once are shown one after another. When the
  robot is connected it also plays the VICTORY gesture (`H 12`).
- **Sections order on the screen:** Robot, Movements, Animations, Games.
- **Settings → Delete achievements:** asks for confirmation and goes back to the initial
  state. Rankings and everything else are not affected.

## Configuration (turning the layer on or off)

All keys are in `config.json` and can be overridden per installation (system file,
environment, user file; see `CONFIG_HOWTO.md`). To switch the whole layer off for an
installation:

```json
{ "achievements_enabled": "false" }
```

in `/etc/ZowiDesktop/config.json` (Windows: `%PROGRAMDATA%\ZowiDesktop\config.json`).

| Key | Default | Meaning |
|-----|---------|---------|
| `achievements_enabled` | `true` | Master switch. `false`: nothing is recorded, shown or locked; the Home button and the Settings entry are hidden, no notice, no gating. Saved progress is kept and comes back when it is turned on again. |
| `achievements_lock_content` | `true` | `false`: achievements are only collectibles and never lock the gamepad movements or the Mouths Editor. |
| `achievements_notify` | `true` | `false`: no "You have unlocked" dialog (the achievement is still recorded). |
| `achievements_robot_celebration` | `true` | `false`: the robot does not play VICTORY on an unlock. |
| `achievements_easter_egg` | `true` | `false`: the hidden corner buttons do nothing. |

**Keyboard switches (run time).** They exist only when the **system file** sets `achievements_allow_shortcuts` to `true` (default `false`; the user file and the environment cannot turn it on). `Ctrl+Shift+L` turns the content locking on or off (like
`achievements_lock_content`) and `Ctrl+Shift+A` turns the whole layer on or off (like
`achievements_enabled`). `Ctrl+Shift+Q` turns the time wait after a failed project quiz on or off (off: nothing is blocked and nothing new gets blocked; the Settings have no such option on purpose, students could use it). Each one announces the new state in the message bar (blue background,
yellow letters: `color_bg_notice` / `color_text_notice`). They last until the app is closed; the config keys stay the defaults. When the shortcuts are off, each key shows a short notice in the message bar instead ("Shortcuts are off on this computer"), saying whether the system file or the factory value decides it (TN25).

**Shortcuts panel (touch screens).** Ten quick clicks on the MAC in the status bar open a panel with the three switches above as checkboxes (label on the left, box on the right), showing each one's state (`Achievements.lockContent`, `Achievements.enabled`, `Projects.quizBlocking`). Same condition as the keys: it opens only when `achievements_allow_shortcuts` is on. Escape or Close shuts it. Component: `AdminShortcutsDialog.qml`.

**Permanent switches (CLI).** `zowi_cli achievements layer on|off|default`, `zowi_cli achievements locking on|off|default` and
`zowi_cli projects quiz-wait on|off|default` leave an administrator choice in the user's session (a running app notices it by itself).
Priority: system file > environment > user file > session choice > compiled `config.json`; the choice only fills in
a key that no override layer sets. See [ZOWI_CLI_HOWTO.md](ZOWI_CLI_HOWTO.md) and [CONFIG_HOWTO.md](CONFIG_HOWTO.md).

Thresholds of the unlock rules. Each takes a positive whole number; a missing or invalid value keeps the default.

| Key | Default | Achievement and meaning |
|-----|---------|-------------------------|
| `achievements_days_of_use` | `4` | `fart`: distinct days the app must be opened. |
| `achievements_timeline_chips` | `15` | `anxious`: items of a Timeline sequence played to the end. |
| `achievements_dance_movements` | `3` | `ascending_turn`: different movements in a Timeline sequence played to the end. |
| `achievements_choreography_kinds` | `3` | `choreographer`: kinds of item (movement, animation, mouth) in a sequence played to the end. |
| `achievements_memory_score` | `12` | `in_love`: points in Memory. |
| `achievements_memory_elephant_score` | `20` | `memory_elephant`: points in Memory. |
| `achievements_mouths_level` | `8` | `mouths_editor`: level in Draw the mouths. |
| `achievements_mouths_sent` | `10` | `mouth_artist`: different mouths sent to the robot. |
| `achievements_sounds_played` | `10` | `dj`: different sounds played on the robot. |
| `achievements_podium_places` | `3` | `podium`: best world-ranking position that counts (3 = top 3). |

The "how to unlock" texts on the collection screen show the numbers in force.

## Storage, reset and the command line

- The progress lives in its own file, **`ZowiAchievements.json`**, next to `ZowiApp.json`
  (e.g. `~/.config/ZowiDesktop/`): the unlocked ids, the app-start counter, the days of
  use and the first visits to the gamepad and the Timeline. Because it is a different
  file, `zowi_cli session clear` never touches it, and a corrupt file reads as the
  initial state.
- `zowi_cli achievements list` shows every achievement and whether it is unlocked;
  `zowi_cli achievements unlock <id|all>` unlocks one or all; `zowi_cli achievements
  lock <id>` locks one again (its usage counters are kept, so its rule can unlock it
  later); `zowi_cli achievements reset` goes back to the initial state. See `ZOWI_CLI_HOWTO.md`.

## Tests

- Core: `test_achievements` (`ctest --test-dir build -R achievements`): catalog, initial
  state, unlock / unlock all / reset, usage counters, distinct-value sets and every rule;
  `test_timeline_score` covers the distinct movements and item kinds. Build the tests with
  `cmake --build build` (`./build.sh` only builds the app and the CLI).
- Manual: play with a fresh config folder (`XDG_CONFIG_HOME=/tmp/x ./build/ZowiDesktop`):
  open the app twice, pass a project quiz, reach level 8 in Draw the mouths, and check
  the collection screen, the locked gamepad buttons and Settings → Delete achievements.
