# Ranking plan for ZowiDesktop

> Planning document (historical). The actual, current behavior is documented in `docs/project/RANKING_HOWTO.md`.

## Contents

- [Context](#context)
- [Key findings](#key-findings)
- [Proposed design](#proposed-design)
- [Deletion policy (decided by the user)](#deletion-policy-decided-by-the-user)
- [Phases and implementation order](#phases-and-implementation-order)
- [Critical files](#critical-files)
- [Risks / open decisions](#risks--open-decisions)
- [Verification](#verification)

## Context

Ranking does not yet exist in ZowiDesktop. There are disabled ranking buttons (`GameTimelineScreen.qml`, `GameMouthsScreen.qml`, `GameMemoryScreen.qml`), unused thresholds (`rankThreshold=3` in `zowi_dice.h`, `rankScoreThreshold=2` in `mouths_game.h`), and only the last score is saved (`zowi_says_last_score`, `mouths_last_score`). The original Android app (`~/ZowiAppReborn`) has local top-10 rankings only for Zowi Says and Mouths, with no backend. The goals are: (1) complete the local logic, (2) define a ranking for games that did not have one (Timeline), and (3) add an online option using the existing GitHub infrastructure.

## Key findings

**Original Android app** (`AndroidCoreRankingController.kt`, `MakerBoxDialogRanking.java`, Zowi Says/Mouths presenters):
- Prefs key `<GAME_ID>_ranking` = JSON `[{points, playerName, timestamp}]`, sorted descending, maximum 10.
- `isScoreInTop10`: true if there are <10 entries or the score is greater than the last one.
- Flow: at the end, points = `size-1` (Says) or `level-1` (Mouths); the score qualifies only if `size>3` / `level>2` **and** it is in the top 10; then a name is requested. Otherwise, a dialog says the player did not qualify.
- UI: overlay dialog (not a screen), rows with position icon, name and points; highlights the last entry. Empty: empty-list text.
- Reset when "forgetting history". Timeline and Gamepad have no ranking (only achievements).

**ZowiDesktop**: no `RankingController`, `RankingScreen` or achievements. `SessionController` exposes only `saveString/getString` to QML (lists = JSON in a string). Android assets already present: `ranking_button.png`, `pressed_ranking_button.png`, `ranking_icon.png`, `ranking_image.png`. i18n uses JSON (`i18n/zowi_{en_US,es_ES,ca_ES,fr_FR,bg_BG}.json`), ranking keys are missing. `new_best` is hardcoded to `score>=12`.

**Online infrastructure**: GitHub Pages (`gh-pages`, `docs/`) is static and read-only; there is no networking code (`Qt6::Network` is absent), no Pages/cron workflows and no secrets. A PAT in the client could be extracted (see `.local/GITHUB_TOKEN_SECURITY.md`). Children's app: privacy/COPPA/GDPR → opt-in, no personal data.

## Proposed design

### Layer 1 — Local ranking (core, Qt-free)

New `src/core/include/zowi/ranking_store.h` + `src/core/src/ranking_store.cpp`, with its own `ZowiRanking.json` file (a generic `SessionStore` separate from the session):
- `struct RankingEntry { int points; std::string playerName; int64_t timestamp; }`.
- `enum class GameId { ZowiSays, Mouths, Timeline }` → `"<game>"` key in `ZowiRanking.json` (JSON array, same format as Android).
- API: `top(gameId)`, `isInTopN(gameId, score)` (N=10), `submit(gameId, name, score)` (inserts, sorts descending, trims to 10, returns position), `best(gameId)`, `clear(gameId)`, `clearAll()`.
- Reuse the JSON serialization/deserialization already used in `timeline_command.cpp` (nlohmann_json).
- Centralized eligibility rules (reuse existing thresholds): Says `size>3`, Mouths `level>2`, Timeline defined below.
- Tests in `src/core/tests/test_ranking_store.cpp` (ordering, trimming to 10, ties, top 10, clear).

### Layer 2 — Controller + UI (GUI)

- `src/gui/controllers/RankingController.{h,cpp}`: Q_INVOKABLE `top(game)` → QVariantList, `qualifies(game, score)`, `submit(game, name, score)`, `best(game)`; `rankingChanged` signal. **No deletion from QML** (see admin policy). Register in `main.cpp` with the others (only once; beware of the duplicate wiring seen in Timeline).
- `src/views/components/RankingDialog.qml` (overlay dialog, like Android): title, `ListView` with rows (position icon + name + points), highlighted last entry, empty state. Reuse `ranking_icon.png`.
- Enable the ranking button (currently `enabled:false`) in all 3 games; show the dialog.
- End-of-game flow: if `qualifies` → ask for nickname (dialog with text field) → `submit` → open ranking highlighting the entry; otherwise → "you did not qualify" message.
- Replace hardcoded `new_best` with `score > RankingController.best(game)`.
- i18n: add keys (`ranking_title`, `ranking_empty`, `ranking_points` plural, `ranking_enter_name`, `ranking_not_qualified`, `ranking_share_online`, etc.) to all 5 locale JSON files, with a context per screen.
- Settings: "Delete achievements" (`SettingsScreen.qml:158`, currently a stub) will delete **only achievements**, never the ranking. Until the achievements layer exists, retain the placeholder text, corrected in all 5 languages (`achievements_stub`: "rankings are not affected").
- Zowi Says/Mouths ranking: score = `size-1` / `level-1` (as on Android) via `ZowiDiceController::gameOver` and `MouthsGameController` (existing points, `ZowiDiceController.cpp:118`, `MouthsGameController.cpp:107`).

### Layer 3 — Timeline ranking (new compared with Android)

User decision: **weighted complexity**. Proposed formula (constants in a core `TimelineScoreConfig`, adjustable and tested):
- Per step: movement = 3 pts × repetitions; gesture/animation = 2 pts × repetitions; mouth = 1 pt.
- Optional speed multiplier for movements (Fast ×1.2 / Medium ×1.0 / Slow ×0.8) — decide during implementation whether to keep it.
- Variety bonus: +2 for each different action type (movement/gesture/mouth) used (max. +6).
- Anti-cheat: the score is awarded **only after completing an entire playback** with real acknowledgments (`TimelinePlayer` reaches `Finished`), and is calculated from the `TimelineStep`s actually sent. Limit the calculation to 40 steps.
- Eligibility: ≥ 5 steps (analogous to the other games' thresholds).
- Calculation in core: `src/core/include/zowi/timeline_score.h` (pure, testable). `TimelineController::sendNextCommand()` (`finished()` branch) emits a `sequenceCompleted(score)` signal; `GameTimelineScreen.qml` offers to save it to the ranking.
- Keep the `anxious` achievement (≥15 commands) for the future achievements layer (out of scope).

### Layer 4 — Online ranking (optional, opt-in)

**Answer to "is GitHub enough?": not quite.** GitHub Pages can *read* (static JSON) but not *write*; storing a PAT in the client (open source, distributed binaries) would leak it. **A minimal write component** is needed. User decision: serverless proxy.

Architecture:
```
App ──POST {game, nick, score, installTs, version, hmac?}──▶ Cloudflare Worker (free)
        │                                   │ validates (caps, rate limit, nickname filter)
        │                                   ▼ commit via GitHub API (token only in the Worker)
        │                              repo/gh-pages: docs/ranking/<game>.json
        └──GET https://eduardomillan.github.io/ZowiDesktop/docs/ranking/<game>.json
```
- Read: `QNetworkAccessManager` → static Pages JSON (cacheable, no dedicated server). If the network fails, use the local ranking (offline-first).
- Write: Worker with KV for IP/installation rate limiting; validates: known game, score ≤ plausible maximum per game (Says ≤ ~60, Mouths ≤ ~40, Timeline ≤ formula limit), nickname ≤ 12 chars with word filter, one submission every N seconds. Maintains top 100 per game and updates the JSON on `gh-pages` (only under `docs/ranking/`, without touching `docs/dists`/`pool`, as required by AGENTS.md).
- Identity: **optional free-form nickname, no accounts**, no personal data or Zowi name. Explicit "share online" checkbox per submission (off by default) + privacy notice (children's app, COPPA/GDPR).
- Honest limitation: scores are reported by the client → cheating is possible. Mitigation: plausible caps, rate limiting and manual moderation (delete JSON entries on `gh-pages`); a client-side HMAC is not secure (open source) and is not used as a guarantee.
- Client: new `src/gui/controllers/OnlineRankingClient.{h,cpp}` class (Qt6::Network, add to CMake `find_package`). `src/core` remains Qt-free (only shared JSON format/validation). Config in `src/config.json` (existing style, strings): `ranking_online_enabled:"false"`, `ranking_online_read_url`, `ranking_online_submit_url`. "Local / World" tab in `RankingDialog.qml`.
- New infrastructure to create (outside the app repository): Cloudflare Worker + secret with a minimally scoped GitHub token (fine-grained, only `contents:write` on this repo). Document in `docs/project/RANKING_HOWTO.md`; do not touch `release.yml`.

## Deletion policy (decided by the user)

- No user can delete the ranking from the app: neither "Delete achievements" nor any other button.
- **Local:** only an admin, through the CLI: `zowi_cli ranking list [game]` and `zowi_cli ranking clear [game|all]` (games: `zowi_says`, `mouths`, `timeline`). `RankingStore::clear/clearAll` remains in core only for that use. The ranking lives in its **own file** (`ZowiRanking.json`), separate from the session (`ZowiApp.json`): `zowi_cli session clear` does not touch it.
- **Online:** only the maintainer, by manually editing the JSON in `docs/ranking/` on `gh-pages` (no deletion endpoint in the client or Worker).

## Phases and implementation order

1. **Local core**: `ranking_store` + tests; `timeline_score` + tests.
2. **Local GUI**: `RankingController`, `RankingDialog.qml`, enable buttons, nickname flow, i18n ×5, reset from Settings, real `new_best`. Integrate Zowi Says and Mouths.
3. **Timeline**: `sequenceCompleted` signal, scoring and ranking.
4. **Online read** (Worker not yet needed): client + read-only world ranking published manually/by Action.
5. **Online write**: Worker, validation, opt-in and privacy, "World" tab.
6. **Docs**: `RANKING_HOWTO.md`, update `PLANNING.md` ("Ranking in games" checkboxes) and the `SCREEN_GAME_*.md` files.

## Critical files

New: `src/core/{include/zowi,src}/ranking_store.*`, `timeline_score.*`, `src/gui/controllers/RankingController.*`, `OnlineRankingClient.*`, `src/views/components/RankingDialog.qml`, tests in `src/core/tests/`.
Modified: `src/gui/main.cpp`, `src/gui/CMakeLists.txt`/`CMakeLists.txt`, `ZowiDiceController.cpp`, `MouthsGameController.cpp`, `TimelineController.{h,cpp}`, `GameMemoryScreen.qml`, `GameMouthsScreen.qml`, `GameTimelineScreen.qml`, `SettingsScreen.qml`, `i18n/zowi_*.json`, `src/config.json`.
Reuse: `SessionStore` (`session_store.h`), JSON serialization from `timeline_command.cpp`, thresholds from `zowi_dice.h`/`mouths_game.h`, `ranking_*.png` assets.

## Risks / open decisions

- Timeline formula: initial values must be validated by playing; keep it in config so it can be adjusted without changing logic.
- Nickname moderation and children: consider disabling submission by default and showing a notice to parents.
- Dependency on an external service (Cloudflare): online ranking should degrade gracefully to local.
- `Session` exposes only strings to QML: use a JSON string or extend `SessionController` with `getInt/setInt`.

## Verification

- Core: `cmake --build build --target test_ranking_store test_timeline_score && ctest --test-dir build -R 'ranking|timeline_score' --output-on-failure`.
- GUI: `./build.sh --gui`; play Zowi Says/Mouths/Timeline, check nickname, ordering, limit of 10, highlighting of the last entry, empty state and deletion from Settings (with and without a robot in demo mode).
- Online: local Worker (`wrangler dev`) against a test repo; test caps, rate limiting, invalid nickname, network failure (local fallback) and that `gh-pages` JSON changes only under `docs/ranking/`.
