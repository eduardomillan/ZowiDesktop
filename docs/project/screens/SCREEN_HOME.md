# SCREEN_HOME — HomeScreen.qml

> Main dashboard: two swipeable pages — "Zowi Apps" (games/modes) and
> "Projects" (the Discover lessons). Top bar with the Settings button (left) and
> a **Ranking + Achievements** pair (right). Connects to the registered robot on
> launch only when `startup_connect` is on (default off: the app waits in
> `Standby` until the user presses Connect in the status bar).

- **File:** `src/views/screens/HomeScreen.qml`
- **i18n context:** `"HomeScreen.qml"`
- Reached from Splash (`replace`) and after registration/wizard dismissal.

## Table of contents

- [Signals](#signals)
- [QML context used](#qml-context-used)
- [Commands sent](#commands-sent)
- [Implementation notes](#implementation-notes)
- [Editable layout properties](#editable-layout-properties)
- [Project grid ordering](#project-grid-ordering)

## Signals

| Signal | Emitted by | Consumed in |
|--------|-----------|-------------|
| `settingsClicked()` | Settings button | `main.qml`: push→ Settings |
| `achievementsClicked()` | Achievements button | `main.qml`: push→ Achievements (`SCREEN_ACHIEVEMENTS.md`); the button is hidden when `achievements_enabled` is `false` |
| `gamepadClicked()` | Gamepad app card | `main.qml`: push→ Pad |
| `zowiSaysClicked()` | Memory app card | `main.qml`: push→ Memory (`pushZowiDice`) |
| `timelineClicked()` | Timeline app card | `main.qml`: push→ GameTimeline (`pushTimeline`) |
| `mouthsClicked()` | Pintabocas app card | `main.qml`: push→ GameMouths (`pushMouths`) |
| `mouthEditorClicked()` | Mouths editor app card | `main.qml`: push→ MouthEditor |
| `projectRequested(projectId)` | A project tile | `main.qml`: push→ ProjectScreen |
| `goSplash()` / `goWelcome()` | DEV nav buttons | `main.qml`: replace→ Splash/Welcome |

The **Ranking** button has no signal: it opens the shared `RankingDialog`
(`Ranking.enabled` hides the button when `ranking_enabled` is `false`), the same
dialog the three games open from their corner button.

## QML context used

- `Ranking` (`enabled`) and `RankingDialog` (`showList()`).
- `Robot`: `connected`, `appId`, `battery`, `situation`,
  `SituationTransportLost`, `activeTransport`, `TransportUsb`,
  `usbAvailable`, `connectToDevice(addr)`, `connectUsb()`.
- `Session`: `loadActiveZowiDeviceAddress()`.
- `Config.get(...)`: theme colors; `Config.devMode`, `Config.devOverlayVisible`
  (DEV nav row).
- `Translator` (via `tr()`).

## Commands sent

- None directly. Auto-connect navigates the backend via `Robot.connectUsb()` or
  `Robot.connectToDevice(savedAddress)`.

## Implementation notes

- Auto-connect on `Component.onCompleted`, skipped in `Standby` (manual start-up,
  `startup_connect` off; see `ARCHITECTURE.md`): USB wins when it is the registered
  transport and available; otherwise reconnect to the saved Bluetooth address.
- The apps model enables `gamepad`, `timeline` (`SCREEN_GAME_TIMELINE.md`),
  `mouths_editor`, `zowi_says` (Memory game — `SCREEN_GAME_MEMORY.md`) and `mouths`
  (Pintabocas game — `SCREEN_GAME_MOUTHS.md`).
- **Corner buttons:** Ranking and Achievements sit in a `Row` anchored like the
  games' corner slot (below the status bar, 12 px from the right edge,
  `spacing: -10`). The ranking art is a half pill (flat right edge) and
  `achievements_d_button.png` is a "D" (flat left edge), so the pair reads as one
  pill, like ranking + help in the games.
- App buttons are gated by `home.robotReady`
  (`Robot.connected && appId !== "" && battery >= 0`); disabled cards are
  grayed out.
- DEV navigation row (Splash / Welcome) visible only with
  `Config.devMode && Config.devOverlayVisible`.

## Editable layout properties

Tuning knobs exposed on the screen root (adjust proportions at build/design
time without touching structure):

| Property | Default | Purpose |
|----------|---------|---------|
| `headerFontSize` | `22` | Pixel size of the "Zowi Apps \| Projects" header text |
| `appsWidthPercent` | `0.9` | Width of the Apps page container as a fraction of the window |
| `appsHeightPercent` | `1.0` | Height of the Apps page container as a fraction of the window |
| `projectsWidthPercent` | `0.9` | Width of the Projects page container as a fraction of the window |
| `projectsHeightPercent` | `1.0` | Height of the Projects page container as a fraction of the window |

## Project grid ordering

The tiles follow the order of `projects/index.json` (`Projects.orderedIds()`),
which is also the progressive unlock order, so reorder that file to change both.
`HomeScreen.qml` only holds the data of each project (`id`, translated `name`,
`icon`, `enabled`), looked up by id; ids missing from `index.json` are not shown.
The tiles fill two rows, left to right (first row: half of them, rounded up).

### Layout of the project tiles

Like the games row, the projects are spread **evenly over the whole width**: a
`Grid` with equal-width columns, each tile centred in its column. The number of
columns is what fits with `cellSpacing` (60 px) between the icons
(`floor((width + cellSpacing) / (iconSize + 8 + cellSpacing))`), so the distance
between icons stays about that value and only the leftover width is shared out.
Rows are separated by `cellSpacing`; the last row is left-aligned in the same columns.

### Achievements on the home screen

- The **Achievements** button (the "D" half of the pair) opens the collection and is
  hidden when the layer is off (`achievements_enabled`); then the Ranking button swaps to
  its round art (`ranking_round_button.png`) so it does not look cut in half.
- Locked tiles (Mouths Editor and projects) show a padlock (`LockBadge`) over them.
- **Projects unlock in order** (`projects_progressive_unlock`): a project tile is locked while the quiz of the previous project in `projects/index.json` is not passed (only while achievements lock content); clicking it shows `project_locked` ("First pass the quiz of …"). The check is `Projects.blockingProjectId(id)`, re-evaluated with `Projects.revision`.
- The **Mouths Editor** tile stays greyed out until the `mouths_editor` achievement is
  earned (`achievementLocked`), only while the layer locks content
  (`achievements_lock_content`); pressing it shows how to unlock it
  (`Achievements.showLockedHint("mouths_editor")`) instead of opening the editor.
- The first Home screen of each launch logs the app start
  (`Achievements.appStarted()`, from `main.qml`): second launch / days of use.
