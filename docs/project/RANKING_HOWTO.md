# Ranking — How To

> How the game ranking works today, who can delete it, and what is still
> pending. Single source of truth; per-game notes live in the
> `screens/SCREEN_GAME_*.md` files.

## Table of Contents

- [Status](#status)
- [Model](#model)
  - [Storage](#storage)
  - [Timeline score](#timeline-score)
- [GUI flow](#gui-flow)
- [Turning the ranking off (per installation)](#turning-the-ranking-off-per-installation)
- [Deleting rankings (admin only)](#deleting-rankings-admin-only)
- [Online ranking](#online-ranking)
  - [Why a server](#why-a-server)
  - [Testing the online ranking by hand](#testing-the-online-ranking-by-hand)
  - [Privacy and AppsEdu](#privacy-and-appsedu)
- [Hosting alternatives (under study)](#hosting-alternatives-under-study)
- [Known limits](#known-limits)
- [Tests](#tests)

---

## Status

| Part | Status |
|------|--------|
| Single global ranking, local (core `RankingStore`) | ✅ Implemented |
| Local players `Player-NNN` (several per install) | ✅ Implemented |
| Zowi Says (Memory), Mouths (Pintabocas) and Timeline add to the ranking | ✅ Implemented |
| World ranking, **read** (Local / World tabs, downloads the public JSON) | ✅ Implemented; hidden until `ranking_online_read_url` is set |
| World ranking, **sharing** (checkbox, taken-number flow, delete, `server/ranking-worker/`) | ✅ Implemented; Worker deployed (see [server/ranking-worker/README.md](../../server/ranking-worker/README.md)); URLs set in `src/config.json` |
| Privacy policy (incl. online-ranking text) | 📝 Draft in `PRIVACY.md`, pending review |

Different from the Android original, which kept a free-text top-10 **per game**
(Zowi Says and Mouths only, no player, no global total, no Timeline).

---

## Model

- **One global ranking.** Each player's total is the sum, over the three games,
  of their **best** score in that game, normalised to points:

  `points(game) = round(100 × best / R)` with `R` = Zowi Says **12**, Mouths **8**,
  Timeline **60** (`RankingScoreConfig`). A score equal to `R` is worth 100
  points; there is no cap. The raw scores are not comparable otherwise
  (Zowi Says = sequence length − 1, Mouths = level − 1, Timeline = weighted
  complexity, see below).
- **Players.** A player is a number **100-999** shown as `Player-123`. That value
  is **both the nickname and the id**. The prefix `Player` is a fixed literal in
  every language (a "jugador" in another language would be another player).
  There is **no free text** anywhere, so real names and bad words cannot enter
  the ranking. 900 numbers are possible (000-099 are not allowed).
- **Several players per install.** One player is *active*; every finished game
  adds to the active player. The first player is created automatically (random
  free number). "New player" shows a random free number, and the dice button
  suggests another one. The number cannot be typed, so nothing personal can be
  entered as a player id (the dialog has no text field for it). The dice button
  works at most 5 times per session (per app run, `RankingController::kMaxNumberChanges`);
  after that the form only keeps the number it shows. The first suggestion does not count.
- **Ties** rank the player who reached the total first.
- **Only improvements count**: a score must beat the player's stored best in that
  game; playing without improving changes nothing.

### Storage

`zowi::RankingStore` (`src/core/include/zowi/ranking_store.h`, Qt-free) keeps
everything in its own file, `ZowiRanking.json`, in the same config directory as
the session file `ZowiApp.json` (e.g. `~/.config/ZowiDesktop/`). Keys:
`players` (JSON array of `{id, zowi_says, mouths, timeline, updated}` as a string)
and `active_player`. Because it is a different file, `session clear` or any
session reset never touches the ranking. Corrupt data reads as an empty ranking;
old per-game keys from early builds are ignored (there is no migration).

### Timeline score

`timelineScore()` (`src/core/include/zowi/timeline_score.h`) gives the raw score of
a **completed** sequence: movement 3 × repetitions, gesture 2 × repetitions,
mouth 1 (ignores repetitions); movement speed Fast +20 % / Slow −20 %; +2 per
distinct item type used; only the first 40 chips count. Constants live in
`TimelineScoreConfig`. It is awarded only when the whole sequence ran with real
robot acks (`TimelineController::sequenceCompleted(score, eligible)`): Stop, a
timeout or a lost robot never score, and sequences under 5 chips are not
eligible.

## GUI flow

- `RankingController` (`Ranking` in QML): `top()`, `players()`, `activePlayer()`,
  `suggestNumber()`, `createPlayer(n)`, `setActivePlayer(n)`,
  `recordScore(game, score)`. **No delete method** by design.
- When a game ends (`GameMemoryScreen`, `GameMouthsScreen`) the screen calls
  `Ranking.recordScore(...)` and the game-over dialog shows
  *"Player-123: 150 pts · position 2"* (and *"New best!"* in Memory when the
  player's best improved). `GameTimelineScreen` records after a completed
  sequence and opens the ranking when the player improved.
- **The player is told how to score:** each game's "How to play" dialog has a
  second paragraph (key `how_to_play_ranking`, rich text with the key words in
  **bold**), separate from the game presentation, on how it adds points (Memory: a point per round, Mouths: a point per
  level, both only if the player's best improves; Timeline: play a sequence of at
  least 5 items to the end, movements > gestures > mouths, variety bonus). The
  ranking dialog has a short "every game adds your best score…" note, and a
  completed Timeline sequence with fewer than 5 items shows a message instead of
  silently not scoring (`ranking_too_short`).
- `RankingDialog.qml` (shared; i18n context `RankingDialog.qml`): the top 10
  (the active player is always shown, highlighted), "New player" and
  "Switch player". The corner **Ranking** button of the three games opens it, and so
  does the **Ranking** button next to Achievements on the **home screen** (both hidden
  when `ranking_enabled` is `false`).
  **Size:** the dialog takes `sizeRatio` (a property of `RankingDialog.qml`,
  default **0.4**) of the app window: width = 40 % of the window width (at least
  380 px), and a height that follows the content with a **minimum of 40 % of the
  window height**; it never exceeds 90 % of the window (the list then scrolls).
  To change it, edit that property or instantiate `RankingDialog { sizeRatio: 0.5 }`.

## Turning the ranking off (per installation)

The `ranking_enabled` key (default `true`) switches the whole ranking on or off
for an installation without recompiling. With `false`, **everything is hidden**
(corner buttons, ranking dialog, the ranking paragraph of the help dialogs, the
game-over total and the Timeline notice) and **nothing is recorded** (no player
is created, no score saved). Data already saved is kept and comes back when it is
turned on again; `zowi_cli ranking` still works for the administrator.

Set it in the system file, which wins over everything else:

```json
{ "ranking_enabled": "false" }
```

in `/etc/ZowiDesktop/config.json` (Windows: `%PROGRAMDATA%\ZowiDesktop\config.json`).
See `CONFIG_HOWTO.md` for the layers and the `allow_*` switches.

## Deleting rankings (admin only)

### Local ranking

- The app has **no way** to delete players or scores: not the achievements reset
  in Settings (its text says rankings are not affected), not any other button.
- Admin, local: the CLI.

  ```bash
  zowi_cli ranking list                # every player with total and per-game bests
  zowi_cli ranking clear Player-123    # remove one player (also: clear 123)
  zowi_cli ranking clear all           # wipe the whole ranking
  ```

  Removing `ZowiRanking.json` by hand also works. `zowi_cli session clear` does
  not affect the ranking. See `ZOWI_CLI_HOWTO.md`.

### World ranking

Deleting the local ranking does **not** remove the online entry (and the other way
round). The online entries live in the Worker's D1 database; `GET /ranking.json`
returns the current public list directly from it. The former file on `gh-pages`
is a historical snapshot and is no longer updated.

- **The player**, from the app: **Delete my entry now** (World tab, shown once
  registered) removes the entry at once and turns sharing off. Unchecking the box only
  stops sending. Without an improvement of the total the entry expires after 30 days,
  and a player pushed out of the top 100 loses the entry (the number is freed).
- **The maintainer** (e.g. to free a number or remove an entry): delete the row in D1:

  ```bash
  cd server/ranking-worker
  npx wrangler d1 execute zowi-ranking --remote \
    --command "DELETE FROM players WHERE number = 123"
  ```

  Changes are reflected on the next read. Historical versions previously published
  remain in the `gh-pages` git history.

## Online ranking

How it works in the app (World tab of the ranking dialog, only when both URLs are
configured and `ranking_online_allowed` is not `false`):

- **Checkbox "Share my score in the world ranking"** — off by default; the choice is
  kept in the session (`ranking_share_online`). Nothing is sent while it is off, and
  the app makes no request at all until the World tab is opened (or sharing was
  already on at start-up).
- Turning it on sends the active player's raw bests; every later improvement of the
  total is sent again. The server computes the total and answers with a secret code
  on the first registration (kept in `ZowiRanking.json`, owner-only).
- **Number taken online** → the dialog says so and offers **Change**: the local
  player gets a free number (scores kept) and the score is sent again.
- **Not enough yet** (no points, or below the top-100 cut) → a friendly message; the
  local ranking is unaffected.
- **Delete my entry now** (shown once registered) removes the online entry at once
  and turns sharing off. Unchecking the box only stops sending; the entry expires
  after 30 days.
- Switching the active local player while sharing registers the new one; the old
  entry just expires.
- Server: `server/ranking-worker/` (Cloudflare Worker + D1). Rules and API are in its
  README; `node server/ranking-worker/test/devserver.js` runs a local stand-in
  (`ranking_online_read_url` = `http://127.0.0.1:8787/ranking.json`,
  `ranking_online_submit_url` = `http://127.0.0.1:8787`) for trying the app.

Design notes:

- **Only the top 100** is kept online. A player whose total does not enter the
  top 100 is not registered online (the local ranking still has them). With
  fewer than 100 players anyone with a total above 0 enters. Players displaced
  from the top 100 are removed and their number is freed.
- **The first to register a number wins.** If it is already online, the server
  answers "taken", the app informs the user and suggests choosing another
  number; accepting renames the local player (scores kept) and resubmits. The
  Worker serialises writes so two simultaneous registrations cannot both win.
- **Two-layer check:** the app reads the public JSON (top 100 and the 100th
  total), decides locally whether the player beats the cut and only suggests free
  numbers; the server is the authority.
- **Ownership token:** the server returns a random secret at registration; it is
  stored only locally and authorises later updates. It is never published. If it
  is lost (reinstall) the number stays taken until the player drops out of the
  top 100, expires or the admin frees it.
- **30-day expiry:** each online entry keeps its last change; with no change in 30
  days it expires and the number is freed. Only an **improvement of the total**
  counts as a change (playing without improving sends nothing). The Worker excludes
  expired entries from reads and cleans them on writes and its five-minute schedule.
  Historical entries previously published remain in the `gh-pages` git history.
- **Abuse:** registering requires a total above the top-100 cut (validated with
  plausible per-game caps) and a per-IP daily limit.
- **Infrastructure:** the Cloudflare Worker serves reads and writes directly
  from D1; no GitHub token or ranking commits are needed.
- Opt-in, only the `Player-NNN` and the normalised totals are sent (no times, no
  history, no other data).

### Why a server

GitHub Pages only serves static files, so it can be read but not written. Writing
from GitHub would need a token inside the app, and the app is open source and
distributed as binaries, so the token would be public. Any write path therefore
goes through a small service that holds the credentials on its side. The current
service is a Cloudflare Worker with a D1 database (`server/ranking-worker/`). An
earlier idea of committing the ranking JSON to `gh-pages` was dropped for this
reason.

Scores come from the client, so the service can only apply plausibility limits and
rate limits; it cannot prove that a score was really played (see Known limits).

### Testing the online ranking by hand

Public addresses: Worker `https://zowi-ranking.eduardo-millan.workers.dev`, current
list `https://zowi-ranking.eduardo-millan.workers.dev/ranking.json`. Deploy the new
Worker before distributing the new read URL. Older builds and installations with
an override for the former GitHub Pages URL will keep showing the old snapshot
until updated or reconfigured.

**Setup.** Rebuild (the URLs are compiled in) and, to keep your real ranking untouched,
run the app with a throw-away configuration folder:

```bash
./build.sh --gui
XDG_CONFIG_HOME=/tmp/zowitest ./build/ZowiDesktop
```

**1. Register and read**

1. Open the ranking: there are two tabs, **Local** and **World** (if not, the read URL
   is not loaded).
2. In **Local** press **New player** and pick a number (e.g. `996`).
3. Play a game (Memory, Mouths or Timeline; demo mode works). With 0 points nothing is
   sent and the app says you are not in the world ranking yet.
4. Open **World**: the list loads.
5. Tick **Share my score in the world ranking**: "Sending…" and then "Sharing as
   Player-996 · position N"; **Delete my entry now** appears.
6. Check the list:
   `curl -s https://zowi-ranking.eduardo-millan.workers.dev/ranking.json`
7. Improve the score in a game: it is resent by itself and the total goes up.

**2. Number already taken**

1. Register the number from a terminal:
   `curl -XPOST https://zowi-ranking.eduardo-millan.workers.dev/submit -d '{"number":995,"zowi_says":1,"mouths":0,"timeline":0}'`
2. In the app create player `995`, play and tick the box.
3. The app says the number already exists and offers **Change**; pressing it moves the
   player to a free number (points kept) and shares it.

**3. Delete**

1. Press **Delete my entry now**: the box is unticked and the button disappears.
2. The list drops the player on the next read.

**Direct checks of the Worker (no app)**

```bash
curl -s https://zowi-ranking.eduardo-millan.workers.dev/health          # {"ok":true}
curl -s -XPOST .../submit -d '{"number":5}'                             # 400 invalid
npx wrangler tail          # in server/ranking-worker: live Worker logs
```

**Cleaning up.** Empty the test entries (this clears the whole online ranking, so do it
only while testing) and remove the throw-away folder:

```bash
cd server/ranking-worker
npx wrangler d1 execute zowi-ranking --remote \
  --command "DELETE FROM players"
rm -rf /tmp/zowitest
```

The app logs `[RankingOnline]` lines in `~/.local/share/ZowiDesktop/ZowiDesktop-YYYY-MM-DD.log`.

### Privacy and AppsEdu

Public sources of AppsEdu (Conselleria d'Educació) list: no advertising, no
payments, no student profiling, no risk to the Conselleria's security or
reputation, cybersecurity tests, and no personal student data in apps. Design
consequences: no free text (nothing personal can be typed), the id is a random
number that does not identify a person (but is a persistent pseudonym once
online → opt-in and covered in `PRIVACY.md` §7), 30-day retention online,
and nothing is sent until the user opts in. To be confirmed with the AppsEdu
channel (GVA SAI) and the Conselleria's data-protection office before publishing
the online ranking. This is not legal advice.

## Hosting alternatives (under study)

Status: **not decided, nothing changed**. The live service is the Cloudflare Worker
described above. This section records the options for hosting the same service on
EduTicTac's own server, so the choice can be made later.

### Options

| Option | Data location and controller | Work | Notes |
|--------|------------------------------|------|-------|
| **A. Keep Cloudflare** (current) | Worker runs in Cloudflare's data centres; D1 region to confirm; Cloudflare, Inc. is a US company (transfers under its DPA) | None | Already deployed and tested. The privacy text has a Cloudflare annex and "country to be defined". |
| **B. EduTicTac server** (proposed) | Contabo, France (EU). Controller to agree with EduTicTac (its policy names Samuel Soriano for its services) | Port the Worker to a small Node service with SQLite | No transfer to the US. Same API, so the app only changes its two URLs. |
| **C. GitHub Pages** | Not possible for writes | — | GitHub Pages serves static files only; writes would need a token inside the app, which is public. Rejected (see "Why a server"). |

### Proposal for B

1. **Code:** `server/ranking-worker/src/d1repo.js` is the only Cloudflare-specific
   file (48 lines). Write a SQLite repository with the same methods, behind the
   same interface that `test/memrepo.js` already implements; keep `service.js`,
   `ranking.js` and the tests unchanged. Replace the Worker's five-minute cron with
   a timer in the Node service.
2. **API contract:** unchanged (`GET /ranking.json`, `POST /submit`, `POST /delete`,
   `GET /health`; see `server/ranking-worker/README.md`).
3. **Hosting:** Docker on EduTicTac's Contabo server; HTTPS via Caddy or nginx with
   Let's Encrypt; daily backups of the SQLite file; a health check on `/health`.
4. **Rollout:** deploy on a test address first and point a development build at it
   (`ranking_online_submit_url` / `ranking_online_read_url` in a user config). Only
   then change the defaults in `src/config.json`, which needs a new release. Keep
   the Cloudflare Worker running until the new defaults are live, then retire it.
5. **Privacy text:** replace the Cloudflare annex and the "country to be defined"
   entries in `docs/project/PRIVACY.md` with EduTicTac as the service provider in
   France. The retention rules and the hashed rate-limit counters stay the same.

### Decisions needed before B

- **Controller and provider:** does EduTicTac accept the ranking under its own
  responsibility, and who administers the server?
- **Maintenance:** who watches uptime, applies updates and restores backups? One
  developer cannot carry this alone without an agreement.
- **Timing:** the Cloudflare service is live now; moving it is only worth doing
  once the EduTicTac server has a named owner.

## Known limits

- Scores are produced by the client, so a local ranking can be edited by anyone
  with access to the file. Not a security feature.
- 900 possible numbers; online only 100 slots at a time.
- Rankings and achievements are independent: "Delete achievements" in Settings does not touch the ranking (see `ACHIEVEMENTS_HOWTO.md`).

## Tests

- Core: `test_ranking_store`, `test_timeline_score`
  (`ctest --test-dir build -R 'ranking|timeline_score'`).
- Manual: play the three games with two players, switch players from the ranking
  dialog, then check `zowi_cli ranking list`.
