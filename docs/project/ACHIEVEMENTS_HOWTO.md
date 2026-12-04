# Achievements — How To

> How the achievements layer works: the 18 achievements, how each one is earned,
> what it locks, how to switch it on or off, where the progress is stored and how
> to inspect or reset it. Ported from the Android app (ZowiAppReborn).

## Table of Contents

- [Status](#status)
- [Model](#model)
- [How each achievement is earned](#how-each-achievement-is-earned)
- [What achievements lock](#what-achievements-lock)
- [GUI flow](#gui-flow)
- [Configuration (turning the layer on or off)](#configuration-turning-the-layer-on-or-off)
- [Storage, reset and the command line](#storage-reset-and-the-command-line)
- [Planned achievements](#planned-achievements)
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

- **18 achievements** in four kinds, in this order: *movements* (`crusaito`,
  `flapping`, `shake_leg`, `tip_toe`, `jitter`, `ascending_turn`, `swing`),
  *animations* (`super_happy`, `sleepy`, `fart`, `confused`, `in_love`, `angry`,
  `anxious`, `magic`, `wave`), *games* (`mouths_editor`) and *robot* (`calibrated`).
- All start locked (the Android app opened `ascending_turn`; here it is earned by dancing, see below).
- Unlocking is permanent until the user deletes the achievements. Unlocking one
  that is already open does nothing, and an unknown id is ignored.
- Each one has a badge (`images/android/<id>_badge.png`, a padlock while locked), a
  title, a description and a "how to unlock" text, all translated
  (`"AchievementsScreen.qml"` context).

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

The game thresholds are the ones of the games' own configuration
(`ZowiDiceConfig::achievementThreshold`, `MouthsGameConfig::achievementLevelThreshold`),
so the rule and the game never disagree. A project whose `achievement_id` is not one
of the 18 (for example the "mouth" project) simply awards nothing.

An easter egg from the original unlocks everything: on the achievements screen press
the three hidden corner areas in order — **bottom-left, top-right, top-left**.

## What achievements lock

Only while the layer **locks content** (`achievements_lock_content`):

- The five gamepad movement buttons — **Shake leg, Jitter, Swing, Flapping and
  Crusaito** — are greyed out and do nothing until their achievement is earned.
  Pressing one shows how to unlock it.
- The **Mouths Editor** tile on the home screen stays greyed out until `mouths_editor`.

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
| `achievements_days_of_use` | `4` | Distinct days of use needed for `fart`. |
| `achievements_easter_egg` | `true` | `false`: the hidden corner buttons do nothing. |

## Storage, reset and the command line

- The progress lives in its own file, **`ZowiAchievements.json`**, next to `ZowiApp.json`
  (e.g. `~/.config/ZowiDesktop/`): the unlocked ids, the app-start counter, the days of
  use and the first visits to the gamepad and the Timeline. Because it is a different
  file, `zowi_cli session clear` never touches it, and a corrupt file reads as the
  initial state.
- `zowi_cli achievements list` shows every achievement and whether it is unlocked;
  `zowi_cli achievements unlock <id|all>` unlocks one or all; `zowi_cli achievements
  reset` goes back to the initial state. See `ZOWI_CLI_HOWTO.md`.

## Planned achievements

Ideas for new achievements. **None of these is implemented**; the catalog still has the
18 above. They only use things the app already does, so each one needs a rule in
`achievements.h`, a hook in the GUI controller, a badge (`images/android/<id>_badge.png`),
texts in the five languages and tests, like the existing ones. "Needs" says what the app
does not record yet.

| Id | Title (working) | Kind | How it is earned | Needs |
|----|-----------------|------|------------------|-------|
| `hello` | Hello, Zowi! | robot | Connect to a robot for the first time (the wizard registers it). | A hook when the first registration completes. |
| `new_name` | A new name | robot | Rename the robot and see the new name confirmed by the robot. | A hook in the rename flow, after the robot answers with the new name. |
| `both_ways` | With and without a cable | robot | Connect to the robot over USB and over Bluetooth (each at least once). | Two "used transport" flags in the store, like the first-visit marks. |
| `new_brain` | A new brain | robot | Install a project firmware on the robot for the first time. | A hook when a firmware upload finishes correctly (Projects). |
| `top_student` | Top of the class | game | Pass the quiz of **every** project that has one. | The set of passed quizzes (today only the award is stored). |
| `mouth_artist` | Mouth artist | game | Send 10 different mouths to the robot (Mouths Editor or the mouth picker). | A counter of distinct mouth patterns sent. |
| `dj` | DJ Zowi | robot | Play 10 different sounds from the Sounds screen. | A counter of distinct sound ids played. |
| `choreographer` | Choreographer | game | Play a Timeline sequence all the way through that uses the three kinds of item: a movement, an animation and a mouth. | Only the played commands, which the completion signal already carries (a pure rule like `ascending_turn`). |
| `memory_elephant` | Elephant memory | game | Reach 20 points in Memory (`in_love` needs 12). | A second threshold in `AchievementRules`. |
| `podium` | On the podium | game | Reach the top 3 of the world ranking. | The position that the ranking client already receives after sharing a score. |

Open points before building any of them:

- **Kinds.** Four exist (`movement`, `animation`, `game`, `robot`). A fifth, "app", would
  fit achievements about using the app itself (for example a streak of days).
- **Locking.** These are collectibles only: none of them should lock content.
- **Thresholds.** The numbers (10 mouths, 10 sounds, 20 points, top 3) are proposals and
  would follow the pattern of `achievements_days_of_use` if they need to be configurable.

## Tests

- Core: `test_achievements` (`ctest --test-dir build -R achievements`): catalog, initial
  state, unlock / unlock all / reset, usage counters and every rule.
- Manual: play with a fresh config folder (`XDG_CONFIG_HOME=/tmp/x ./build/ZowiDesktop`):
  open the app twice, pass a project quiz, reach level 8 in Draw the mouths, and check
  the collection screen, the locked gamepad buttons and Settings → Delete achievements.
