# CLI diagnostic commands — analysis

> Status: **analysis and implementation plan, work to start soon** (written
> 2026-12-05; tracked as TN17 in `.local/TODO.md`). Expands the M13 item
> "Complete CLI with diagnostic commands" of `docs/project/PLANNING.md`, and the
> short "Planned diagnostic commands" section of
> `docs/project/ZOWI_CLI_HOWTO.md`. **Phase 1 (`config sources`) is done** (tests
> pass; see Phase 1 below). **Phases 2 (`logs`) and 3 (`doctor`, Linux) are done**: their tests pass. **Phase 4 (`doctor` on Windows) is written**, not compiled on Windows yet. **Phase 5 (`status` extended) is done**; the situation names and texts are in core (`connection_rules`). **Phase 6 (`version --check`, `doctor --network`) is done** on Linux: the update rules are in core (`update_check`), the GUI reads the same rules through `UpdateRulesController` (no JS copy), and the CLI makes the HTTP requests (`cli_network.cpp`). The checks of `doctor` take facts gathered by the CLI (`src/cli/cli_doctor.cpp`) and decide the levels in core (`src/core/src/diagnostics.cpp`), so they are tested with made-up facts. When the work starts: add the items to
> `.local/TODO.md` (and update its Introduction); when the commands exist, merge
> this into `ZOWI_CLI_HOWTO.md` and delete this file.

## Table of contents

- [What is written today](#what-is-written-today)
- [What the CLI answers today, and what it cannot](#what-the-cli-answers-today-and-what-it-cannot)
- [Findings from reading the code](#findings-from-reading-the-code)
- [Proposed commands](#proposed-commands)
- [Design](#design)
- [Windows and Linux parity](#windows-and-linux-parity)
- [Privacy](#privacy)
- [Tests](#tests)
- [Implementation plan](#implementation-plan)
- [Pending idea: support bundle](#pending-idea-support-bundle)
- [Open questions](#open-questions)

## What is written today

| Where | What it says about CLI diagnostics |
|---|---|
| `docs/project/PLANNING.md` (M13) | One line: "Complete CLI with diagnostic commands" (unchecked). The "Developer diagnostics overlay" (the GUI DEV panel) is done (M-early). |
| `docs/project/ZOWI_CLI_HOWTO.md` | Section "GUI and CLI: what each covers" (table) and "Planned diagnostic commands": `doctor`, `logs`, `config sources`, `status` extended, `version --check`, with priorities; out of scope: timeline, games, dice, mouth editor, online ranking; three open questions. |
| `docs/project/ZOWI_CLI_SHELL.md`, `.local/TODO_SHELL_HISTORY.md` | The persistent `shell` and its pending history (arrow-up recall). Not diagnostics, but `shell` is the natural place to run them over one connection. |
| `docs/project/TESTING.md` | CLI black-box tests (no robot), Bluetooth and USB suites; the `dialout` and `cap_net_admin` requirements are described here and in `BUILD.md`. |
| `docs/project/TRANSPORT_HOWTO.md` | The connection `Situation` states (Demo, Unregistered, Connecting, Connected, Disconnected, TransportLost, Standby) and the USB identity mismatch. |
| `docs/project/CONFIG_HOWTO.md` | The config layers (system > environment > user > compiled) and `log_level`. |
| `docs/project/PRIVACY.md` | Logs may contain the Bluetooth address, the robot name and the messages exchanged with it. |

## What the CLI answers today, and what it cannot

| Question a technician asks | Today | Gap |
|---|---|---|
| Is the robot reachable, and which one is it? | `status` (live read; falls back to cached values marked `(cached)`) | Does not say *why* it is unreachable, nor the internal situation, nor the registered transport. |
| Which serial ports are there? | `ports` | Does not say whether the user may open them. |
| What is saved? | `session list`, `ranking list`, `achievements list` | Does not say whether the files are readable, writable or valid. |
| Which config is in effect? | `config list`, `config get` | Does not say **where each value comes from** (system, environment, user, compiled). |
| What happened? | Nothing: the GUI writes a daily log, the CLI has no way to read it. | No `logs`. |
| Is a new version available? | Only in the GUI (Settings). `--version` prints the number. | No check. |
| Is the machine set up correctly (Bluetooth, permissions)? | Nothing; the user finds out when a command fails. | No `doctor`. |

## Findings from reading the code

These are read from the code, not tested on a real machine.

1. **Config origin is not tracked.** `ConfigStore` only offers `layerStatus()`
   (which layer files exist) and `definedBySystem(key)`. `applyOverrides()` merges
   key by key without remembering the winner, so `config sources` needs a small
   change in core (a per-key origin map filled while merging).
2. **The CLI writes no log file.** `src/cli/cli_state.cpp` installs a handler that
   prints `[DEBUG]/[WARN]/[ERROR]` to stderr; only the GUI (`src/gui/main.cpp`,
   `openLogFile()`) writes a log. The GUI's policy, which the CLI log copies
   (**decided 2026-12-05/06**):
   - **Creation:** one file per day, `ZowiDesktop-YYYY-MM-DD.log`, opened in
     append mode (several runs of the same day share the file), created on
     start-up if missing, in `<GenericDataLocation>/ZowiDesktop` (on Linux
     `~/.local/share/ZowiDesktop/`). The folder does **not** depend on the
     application or organization names, so the CLI can build it without them.
   - **Deletion:** none. The GUI never removes old files, so they pile up until
     someone deletes them by hand.
   - **The CLI:** `ZowiCLI-YYYY-MM-DD.log`, same folder, same creation rule,
     same (no) deletion. Separate file because the GUI and the CLI can run at
     the same time (no interleaved lines, and the source of each line is
     clear).
3. **The CLI reads the compiled config by a relative path.** `cli_state.cpp` opens
   `src/config.json`, so it only finds the compiled defaults when run from the
   repository root (the tests do exactly that). `doctor` should check this and say
   so; an installed CLI would need another source for the defaults.
4. **The update check lived in QML/JS (resolved in phase 6: the rules are in core).** `UpdateCheck.js` (version compare and
   parsing) and the HTTP request are in `SettingsScreen.qml`; only the JS has
   unit tests. `version --check` means moving the comparison and parsing into
   core (Qt-free) and doing the HTTP request from the CLI side.
5. **The situation logic is already in core.** `computeSituation(SituationInputs)`
   in `core/connection_rules.h` is Qt-free, so `status` and `doctor` can print
   the same situation as the GUI without duplicating the rules.
6. **Permissions are known but scattered.** The `dialout` group (USB) and
   `cap_net_admin` (flashing over Bluetooth) are explained in `BUILD.md`,
   `TESTING.md` and the CLI HOWTO, and failures are reported command by command.

## Proposed commands

### `doctor` (high)

Read-only checks, one line each (`OK` / `WARN` / `FAIL`), a fix hint under every
`WARN`/`FAIL`, and an exit code: `0` all OK, `1` warnings, `2` failures. Options:
`--json` (for scripts and bug reports) and `--network` (adds the network checks;
without it, no network access).

| Group | Check | Linux | Windows |
|---|---|---|---|
| Bluetooth | Adapter present and powered, not blocked | BlueZ / `bluetoothd` running, `rfkill` | Bluetooth radio on |
| Bluetooth | Flashing capability | `cap_net_admin` on the binary (`getcap`) | not needed |
| USB | Serial ports found and openable | `/dev/ttyUSB*`, `/dev/ttyACM*`; user in `dialout` | COM ports; driver present |
| Config | Layers in effect, `allow_*` switches, compiled defaults readable (finding 3), values out of range | same | same |
| Data | Session, ranking and achievements files: exist, valid JSON, writable | same | same |
| Data | `i18n/` locales and firmware `.hex` files found | same | same |
| Robot | Registered robot and transport; last known battery and App ID | session | session |
| Network (`--network`) | GitHub reachable; EduTicTac index reachable | same | same |

It only reports. For each problem it prints the exact command to fix it (for
example adding the user to `dialout`), but never runs it.

### `logs` (high)

`--path` (print the log folder and the file names), `--tail N` (last N lines,
default 50), `--day YYYY-MM-DD`, `--errors` (only warnings and errors) and
`--source cli|gui|all` (default `all`: both files of that day merged by the
timestamp every line starts with). Needs finding 2 (the CLI log) first.

### `config sources` (high)

Each key with its value and origin (`system`, `environment`, `user`, `default`).
Needs finding 1. Also flag keys that a lower layer tried to set but were ignored
because `allow_user_config` / `allow_environment_config` is `false`, which is the
usual question when "my setting does nothing".

### `status` extended (medium)

Add the internal situation (finding 5), the registered transport, and the time
since the last message from the robot, to tell "no robot" from "robot not
responding". Keep the current output unchanged by default and add the new lines
below it, so existing scripts and tests do not break.

### `version --check` (medium)

The same check as Settings > Search for updates, printing "up to date" or the new
version and how to get it (apt, AppImage, Windows). Needs finding 4. Uses the
network, so it never runs unless asked.

## Design

- **Core, Qt-free:** a small `diagnostics` module with each check as a function
  that takes a *probe* interface (file exists, read file, list ports, run a
  query) and returns `{id, level, message, hint}`. Real probes are written per
  platform in the CLI/backends; fake probes make the checks unit-testable with
  no hardware. Same pattern as the rest of `src/core`.
- **CLI:** only parses options, runs the checks, formats text or `--json`, and
  sets the exit code.
- **GUI reuse (later, optional):** the same checks could feed the DEV panel or a
  "copy diagnostics" button in Settings, so a teacher can paste the result into
  a support email without a terminal. Not part of the first step.
- **Texts:** these commands are for administrators, in English like the rest of
  the CLI. The kids-texts rule of `AGENTS.md` is for the app, not for this.
- **`shell`:** `doctor`, `logs` and `status` should also work as verbs of the
  persistent `shell`, over the connection it already holds.

## Windows and Linux parity

The aim is that both platforms run the same functions whenever possible (same
principle as TN16). `doctor` has one list of checks with a probe per platform;
a check that does not apply (for example `cap_net_admin` on Windows) is shown as
`n/a`, not left out. The Windows black-box orchestrator
(`run-cli-blackbox-win.sh`) only runs backend-agnostic cases, so the new tests
must keep a backend-independent part (`--json` schema, exit codes, `n/a`).

## Privacy

Logs can contain the Bluetooth address, the robot name and the messages
exchanged with it (`PRIVACY.md`); the CLI log holds the same kind of data. The
new commands (`doctor`, `logs`, `config sources`) only print on the screen, so
the user sees what they would share. Nothing is sent anywhere. The pending support bundle would need redaction (see its section).

## Tests

- **Unit (core):** every check against fake probes: OK, WARN and FAIL cases,
  hint text present, exit code mapping, `--json` shape, config origin map for
  the four layers (extend `test_config_store`).
- **CLI black-box (no robot):** `doctor` on an empty home with an isolated
  `XDG_CONFIG_HOME` (the orchestrators already do this); `logs` with a
  throwaway log folder; `config sources` with a system file, an environment
  variable and a user file; `status` default output unchanged.
- **Real hardware (manual):** `doctor` with Bluetooth off, user outside
  `dialout`, binary without `cap_net_admin`, robot unplugged. Listed in
  `docs/project/TESTING.md` when done.

## Implementation plan

Each phase is a separate, shippable step: it builds, passes `ctest` and updates
the docs (`CHANGELOG.md` for users, `ZOWI_CLI_HOWTO.md`, `CONFIG_HOWTO.md` if a
key appears, `TESTING.md`). Do them in this order; every phase leaves the CLI
working. The support bundle is a separate pending idea (see its section); nothing else blocks a phase.

### Phase 1 — `config sources`

- `src/core/include/zowi/config_store.h` + `src/core/src/config_store.cpp`:
  remember the origin of each key while `applyOverrides()` merges (compiled,
  user, environment, system) and expose it (e.g. `originOf(key)`), plus the keys
  a lower layer set but that were ignored because `allow_user_config` /
  `allow_environment_config` is `false`.
- `src/cli/main.cpp` + `src/cli/cli_commands.cpp`: `config sources` (table:
  key, value, origin); `config list` and `config get` keep their output.
- Tests: extend `src/core/tests/test_config_store.cpp` (four layers, ignored
  layers); black-box `test_config.sh` (system file + environment + user file in
  a throwaway `XDG_CONFIG_HOME`).
- Done when: with a user file and `allow_user_config=false`, the command shows
  the value from the compiled default and says the user file was ignored.

### Phase 2 — CLI log file and `logs`

Decision taken: the CLI writes its own daily log (finding 2).

- **Writing.** `src/cli/cli_state.cpp` (`installLogHandler`) also appends each
  message to `ZowiCLI-YYYY-MM-DD.log`, in the folder the GUI uses, with the same
  line format as the GUI's (`[YYYY-MM-DD HH:MM:SS.mmm] LEVEL (category) text`).
  It applies the `log_level` filter like stderr does. Stderr output stays as it
  is. Writing is best effort: if the file cannot be opened (read-only home,
  full disk) the command carries on and only prints one warning. The raw
  terminal screens (`control`, `calibrate`) are not logged, only the messages
  that go through the log handler.
- **Folder.** One helper in core (Qt-free) that returns the log folder for the
  platform and the file name for a day and a source, so the CLI and the tests
  agree with `src/gui/main.cpp`; if the GUI rule cannot be reproduced without Qt,
  keep it in the CLI side and test it there.
- **Reading.** `logs` with `--path`, `--tail N`, `--day`, `--errors`, `--source`;
  a Qt-free reader (tail, day, level filter, merge by timestamp) in core.
- **Retention.** The same as the GUI: none. Old CLI log files are not deleted
  (see finding 2). If the folder ever needs a limit, it is a separate task for
  both logs.
- **Docs.** Update `docs/project/PRIVACY.md` (both language blocks): the CLI also
  keeps a technical log with the same kind of data as the GUI's. Add the file
  name to the runtime logs note in `AGENTS.md` and to `ZOWI_CLI_HOWTO.md`.
- **Tests.** Core unit tests of the reader on temporary files (tail, day, errors,
  merge of two sources, empty file); black-box: run a failing command with a
  throwaway log folder and check that `ZowiCLI-<today>.log` has the error and
  `logs --errors` shows it; "no log yet" exits cleanly with a clear message; a
  read-only log folder does not break the command.
- **Done when:** after running any command, `zowi_cli logs --tail 20` shows its
  last lines, `--errors` only warnings and errors, and `--source gui` shows the
  GUI's file.

### Phase 3 — `doctor` (Linux first)

- New `src/core/include/zowi/diagnostics.h` + `src/core/src/diagnostics.cpp`:
  the `Check` result (`id`, `level`, `message`, `hint`), a probe interface and the
  check list (see [Proposed commands](#proposed-commands)). Register the test in
  `src/core/tests/CMakeLists.txt` (`test_diagnostics.cpp`, fake probe in
  `fakes.h`).
- Linux probes in `src/cli/` (Bluetooth adapter and `rfkill`, `getcap`,
  `dialout`, serial ports, data files), config checks via phase 1, compiled
  defaults readable (finding 3).
- `doctor` subcommand: text output, `--json`, exit codes 0/1/2; `--network`
  later in phase 6.
- Tests: unit tests per check with the fake probe (OK, WARN, FAIL, hint, exit
  code, JSON shape); black-box on an empty home (never fails with a crash, exit
  code in {0,1,2}, `--help` lists it, as `test_help.sh` requires).
- Done when: `doctor` on a machine with Bluetooth off or without `dialout`
  prints the failing line plus the exact command to fix it.

### Phase 4 — `doctor` on Windows

- Windows probes (Bluetooth radio, COM ports and drivers, data files) behind
  the same check list; checks that do not apply show `n/a`.
- Tests: `run-cli-blackbox-win.sh` gets only the backend-independent cases
  (JSON schema, exit codes, `n/a`).
- Done when: the CI job `tests-windows.yml` passes with `doctor` included and
  a manual run on a Windows machine shows the same check list as Linux.

### Phase 5 — `status` extended

- Add, **below** the current lines, the internal situation
  (`computeSituation`), the registered transport and the time since the last
  message from the robot. The default output must not change for the existing
  lines.
- Tests: black-box on the "no device paired" and cached outputs; unit test of
  the new text for each situation.

### Phase 6 — `version --check` and `doctor --network`

- Move the version comparison and the response parsing from
  `src/views/components/UpdateCheck.js` to core (Qt-free) with unit tests;
  keep the QML check working through a thin adapter, or leave the JS in place
  and duplicate only if the move is too invasive (decide then; note it in the
  CHANGELOG).
- The CLI does the HTTP request (never at start-up, only when asked).
- Done when: the CLI and Settings give the same answer for the same version.

### Cross-cutting rules

- Every new command appears in `--help` (checked by `test_help.sh`), in
  `docs/project/ZOWI_CLI_HOWTO.md` (table of contents, quick reference and its
  section), and in the "GUI and CLI: what each covers" table.
- Commands are read-only unless stated; none writes outside the log folder.
- Run `ctest --test-dir build --output-on-failure` and `./run-tests.sh` after
  each phase.
- Effort (rough): phase 1 small, 2 small to medium, 3 medium, 4 medium, 5 small,
  and 6 medium.

## Support bundle (phase 7)

Decided 2026-12-08 and implemented (`zowi_cli support-bundle`): support is done by the teachers,
the bundle is a zip, and nothing is obfuscated. The text below is the original analysis.

**What it is.** A `zowi_cli support-bundle` command that packs, in one file (a
`.zip` or a folder), everything a technician usually asks for when something
fails: the `doctor` output, the last days of both logs, the config with the
origin of each value (`config sources`) and the version. The teacher sends that
one file instead of copying text from the terminal piece by piece.

**Why it is not in the plan yet.** The logs hold the robot's Bluetooth address
and name, and possibly the player's name (`PRIVACY.md`), so the bundle must hide
them before it is shared: keep only the manufacturer prefix of the address
(`zowi_mac_prefix`), and blank the robot and player names. That needs a
decision and a review of the privacy policy. It also depends on `doctor`, `logs`
and `config sources` existing, so it can only come after phase 3.

**If it goes ahead.** One more phase after the others: the command, the
redaction rules, a unit test of the redaction (an address and a name must not
appear in the output), and the `PRIVACY.md` update.

## Open questions

- **Who does support at the school?** Teachers, an administrator or an external
  technician. This decides how much must be readable without a terminal and
  whether the GUI "copy diagnostics" is worth doing.
- ~~Should the CLI write the daily log too?~~ **Decided (2026-12-05): yes, its
  own file** `ZowiCLI-YYYY-MM-DD.log` in the same folder (see finding 2 and
  phase 2); same creation and deletion policy as the GUI's (one file per day,
  append, never deleted).
- **Where do the compiled defaults come from in an installed CLI?** Finding 3:
  today only from the repository folder.
- **Is `doctor` only a report?** Proposal: yes, never repairs.
- **`--json` stable?** If scripts will depend on it, the schema becomes a public
  contract and needs a version field.
