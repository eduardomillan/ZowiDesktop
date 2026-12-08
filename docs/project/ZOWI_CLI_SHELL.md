# Zowi CLI Shell — Design

Status: implemented (v1). Design agreed before implementation; this document
records the decisions so the future daemon work can build on them.


## Table of Contents

- [Motivation](#motivation)
- [Goals and non-goals](#goals-and-non-goals)
- [Options considered](#options-considered)
- [UX specification](#ux-specification)
  - [Command history](#command-history)
- [Command set](#command-set)
- [Technical design](#technical-design)
- [Limitations](#limitations)
- [Testing plan](#testing-plan)
- [Future work: daemon mode](#future-work-daemon-mode)


## Motivation

Every action-oriented CLI subcommand (`move`, `gesture`, `mouth`, `sing`) is a
one-shot process: it goes through `sendOneShotCommand()`, which connects,
sends a single command, waits for the final ack and disconnects. Each
invocation therefore pays the full connection cost:

- Bluetooth SPP connect, plus the STATE-pin reset cycle: the first connect
  makes the robot reboot, the backend auto-reconnects, and the link has to
  settle before it is usable (see the stabilisation loop in
  `installFirmwareToPairedZowi`, `cli_util.cpp`).
- USB serial: the robot needs time to boot and start emitting data, so the
  default timeout is raised to 8 s.

Chaining a gesture, a mouth pattern and a melody means three connections and
three robot reset cycles, several seconds apart, for what is conceptually one
performance. A persistent connection removes that latency: connect once, then
fire commands as fast as the robot accepts them.


## Goals and non-goals

**Goals**

- Keep a single connection open while several commands are sent in sequence.
- Support interactive use (human at the terminal) and scripted use (commands
  piped from another process) with the same code path.
- Reuse the existing protocol builders and connection helpers; no new
  protocol or backend work.
- Keep the change small and aligned with the existing command patterns
  (`control` and `calibrate` already hold long-lived interactive sessions).

**Non-goals (v1)**

- Multi-client access: only one process can hold the SPP/serial channel at a
  time (the GUI competes for the same channel; this is true today for every
  command, the shell just holds it longer).
- Completion or fancy line editing (left/right cursor moves, search). The history
  of the session (up/down arrows) is done, see [Interactive mode](#interactive-mode).
- A background daemon that outlives the invoking shell (deferred, see
  [Future work](#future-work-daemon-mode)).


## Options considered

| Option | Description | Verdict |
|--------|-------------|---------|
| A. Interactive shell subcommand | New `shell` subcommand: connect once, read command lines from stdin, execute each against the open connection | **Chosen** |
| B. Batch mode via stdin | Same loop, but stdin is a pipe/file: read lines until EOF. Falls out of A almost for free (the codebase already branches on `isatty`) | **Chosen** (comes with A) |
| C. Daemon + Unix socket | `connect --daemon` holds the connection in the background; other processes send commands over IPC | Deferred: protocol, lifecycle and locking are a project of their own, and the daemon would fight the GUI for the channel |


## UX specification

### Interactive mode

```console
$ zowi_cli shell
Connecting to B4:9D:0B:32:41:0E...
Connected.
  Name:    Zowi
  App ID:  ZOWI_ALLOCATOR_V2
  Battery: 87%

Commands: move <dir> [cycles] [speed] | gesture <name|id> |
          mouth <name|id|0/1> | sing <name|id> | stop | status | help | quit
ZOWI_CLI:Zowi> gesture happy
Sent: gesture happy
ZOWI_CLI:Zowi> mouth heart
Sent: mouth heart
ZOWI_CLI:Zowi> move fw 3 f
Cycle 1/3 completed.
Cycle 2/3 completed.
Cycle 3/3 completed.
ZOWI_CLI:Zowi> stop
Sent: stop
ZOWI_CLI:Zowi> quit
Disconnected. Bye!
```

- A prompt of the form `ZOWI_CLI:<name>` — with the connected robot's name,
  e.g. `ZOWI_CLI:Zowi>` when the name was never received — is printed when
  stdin is a TTY.
- **History:** in a terminal, `↑`/`↓` recall the commands of the session; see
  [Command history](#command-history).
- Piped input (batch mode) is read with `std::getline`, as before.
- Empty lines are ignored; lines whose first non-blank character is `#` are
  treated as comments (useful in scripts).
- On `quit`, `exit`, `q` or EOF the robot is sent a `stop` command (if still
  connected) and the link is closed, releasing any bound RFCOMM TTY.

### Command history

In the interactive shell, the arrow keys bring back the commands typed earlier in the
session, like in a terminal, so a movement or a gesture can be repeated or corrected
without typing it all again.

```
ZOWI_CLI:Zowi> move fw 3 fast
ZOWI_CLI:Zowi> gesture happy
ZOWI_CLI:Zowi>                 ← press ↑: "gesture happy" appears
ZOWI_CLI:Zowi>                 ← press ↑ again: "move fw 3 fast"
```

Press `Enter` to run the command shown, or edit it first. `↓` goes back towards the newest
commands; past the newest one, the line you were typing before pressing `↑` comes back.

| Key | What it does |
|-----|--------------|
| `↑` | The previous command (older); at the oldest one it stays there |
| `↓` | The next command (newer); past the newest, what you were typing |
| `Enter` | Run the line |
| `Backspace` | Delete the last character (accents and `ñ` are deleted whole) |
| `Ctrl-U` | Clear the whole line |
| `Ctrl-D` | On an empty line: leave the shell, like `quit`; with text: nothing |
| `Ctrl-C` | Leave the shell (Zowi stops and the connection is closed properly) |

**What is remembered**

- The commands of **this session only**: closing the shell forgets them.
- Up to **200** commands; past that, the oldest ones go.
- A command typed twice in a row is kept once.
- Empty lines and comments (lines starting with `#`) are not kept.
- Commands are kept even when they fail (an unknown command, a typo), so they can be
  recalled and corrected.

**Leaving the shell**

| How | What happens |
|-----|--------------|
| `quit`, `exit`, `q` | Zowi stops and the connection closes |
| `Ctrl-D` on an empty line | The same |
| `Ctrl-C` while typing | The same; the terminal is left as it was |
| `Ctrl-C` while a command runs | The shell ends as soon as that command finishes |

**Scripts.** When the commands come from a file or a pipe there is no history and nothing
changes (see [Batch mode](#batch-mode)).

**Limitations**

- No moving the cursor inside the line: `←` and `→` do nothing. To change something in the
  middle, delete back to it or clear the line with `Ctrl-U`.
- No search through the history, and it is not saved between sessions.
- Windows: the shell works, but without history and without these keys yet.
- Very long lines: if a command is wider than the terminal, recalling another one may leave
  part of the old line on the screen; it does not affect what is run.

**Implemented (2026-12-08, Linux).** Tried by hand in a terminal with a real robot.

- The history rules (store, recall, draft, the 200 limit, consecutive repeats) are
  `zowi::ShellHistory` in core (`shell_history.{h,cpp}`), unit-tested in `test_shell_history`.
- The line reader is `src/cli/line_editor.cpp`: it switches the terminal to raw mode only
  while the line is typed, reusing `enableRawMode()` / `disableRawMode()` of `cli_util`, and
  decodes the arrow keys itself. `runShell` installs a SIGINT handler that sets `g_quit` and
  restores the terminal, plus `atexit(disableRawMode)`.
- Decisions: history in memory, per session (no file); Windows later.
- Discarded: GNU readline (system dependency, GPL) and a vendored linenoise (a third-party
  convention the repository does not have, for ~150 lines of own code).

**Still to do**

- **Windows:** the same keys and history in the Win32 console. `readShellLine` falls back to
  `std::getline` there today; the raw console mode and the virtual-key decoding already in
  `cli_util.cpp` (`enableRawMode`, `readKey`) are the base. To be built and tried on a
  Windows machine.
- **Optional:** keep the history between sessions, if it turns out to be useful.
- **Optional:** `←`/`→` cursor moves and a search, if they are asked for.

### Batch mode

When stdin is not a TTY the same loop reads until EOF, which makes the shell
usable from scripts and other processes:

```bash
printf "gesture 3\nmouth 5\nsing 4\n" | zowi_cli shell
zowi_cli shell < sequence.txt
```

Output is identical to interactive mode, minus the prompt. The exit code is
`0` when the session ran (individual unknown commands are reported but do not
abort the batch), `1` when the connection could not be established.


## Command set

| Command | Action | Protocol |
|---------|--------|----------|
| `move <dir> [cycles] [speed]` | Run `cycles` gait cycles (>= 1, default 1) and stop automatically; `dir` is a movement name, 2-letter alias or firmware MoveID 1-20 from `zowi_cli move --list` (all 20 firmware movements: forward/fw, backward/bk, left/lf, right/rg, updown/ud, moonwalker-left/ml, moonwalker-right/mr, swing/sw, crusaito-forward/cf, crusaito-backward/cb, jump/jp, flapping-left/fl, flapping-right/fr, tiptoe-swing/ts, bend-forward/bf, bend-backward/bb, shake-leg-left/sl, shake-leg-right/sr, jitter/jt, ascending-turn/at); `speed` ∈ slow/s, medium/m, fast/f (default medium) | M |
| `gesture <name\|id>` | Play a gesture (1–13, same names as `zowi_cli gesture --list`) | H |
| `mouth <name\|id\|0/1>` | Show a mouth/LED pattern (0–30), or a raw binary pattern | L |
| `sing <name\|id>` | Play a melody (1–19) | K |
| `stop` | Stop movement | M |
| `status` | Print the cached robot identity (name, app ID, battery) without sending anything | — |
| `help` | Print the command summary | — |
| `quit`, `exit`, `q` | Disconnect and leave | — |

Name-to-id parsing uses exactly the same tables and mapping as the one-shot
subcommands (`parseNameOrId` + the shared name tables, and the shared
`buildMoveCommand` for movements), so `gesture happy`, `gesture 1`,
`mouth heart`, `mouth 13`, `move jump` and `move 11` behave identically in
both places.

### Raw mouth patterns

Besides names and ids, `mouth` accepts a raw binary pattern (`0`/`1` digits,
max 32), mirroring the firmware's `L` command, which parses any binary value
(`receiveLED` → `strtoul(arg, nullptr, 2)`). The token is read as a **binary
value**: missing digits are leading zeros, so the 30 bits of the 5×6 matrix
can be written without the 2 unused top bits. Layout (hardware-verified, see
`docs/project/ZOWILIBS.md`): bit 29 = top-left, bit 0 = bottom-right.

```text
ZOWI:Zowi> mouth 001001001001001001001001001001
Sent: mouth raw 001001001001001001001001001001    # two vertical bars (columns 3 and 6)
ZOWI:Zowi> mouth 00000001000010010100001000000000
Sent: mouth raw 00000001000010010100001000000000  # the okMouth check mark
```

Tokens whose binary value fits 0–30 stay catalog ids (`mouth 25` is the
`ok` mouth, not a pattern); a `0/1` token of 25+ digits is always raw.


## Technical design

### Files touched

| File | Change |
|------|--------|
| `src/cli/cli_commands.h` | `ShellArgs` struct + `runShell()` declaration |
| `src/cli/cli_commands.cpp` | Hoisted name tables; command-builder helpers shared with the one-shot commands; `runShell()` implementation |
| `src/cli/main.cpp` | `shell` subcommand registration (options mirror `move`/`gesture`) and dispatch |
| `docs/project/ZOWI_CLI_SHELL.md` | This document |

### Shared helpers (refactor, no behaviour change)

The gesture/mouth/melody name tables currently live as function-local
statics inside `runGesture`/`runMouth`/`runSing`. They are hoisted to
file-scope constants so both the one-shot commands and the shell parse names
identically. Thin builders encapsulate the id math (gesture protocol ids are
1-based, mouth/melody enums are 0-based):

```cpp
static bool buildMoveCommand(const std::string &direction,
                             const std::string &speed,
                             std::string &cmd);
static bool buildGestureCommand(const std::string &token,
                                std::string &cmd, std::string &desc);
static bool buildMouthCommand(const std::string &token,
                              std::string &cmd, std::string &desc);
static bool buildSingCommand(const std::string &token,
                             std::string &cmd, std::string &desc);
```

`runMove`/`runGesture`/`runMouth`/`runSing` are rewritten in terms of these
helpers; their CLI behaviour (error messages, `--list`, exit codes) is
unchanged.

### Connection flow (`runShell`)

1. Resolve the backend: explicit `--backend`, else the transport registered
   in the session (`activeZowiTransport`, `bt` → `bluetooth`), else
   Bluetooth — the same resolution `sendOneShotCommand` performs.
2. Resolve the target address: `--address`, else `activeZowiDeviceAddress`.
   Error out with "Run 'connect' first" if neither is set.
3. `prepareFlashBackend()` → Qt Bluetooth SPP or serial backend; for the
   non-native Qt backend run `discoverDevice()` first (BlueZ requirement).
4. Connect and wait for `g_connected` (`waitUntil`), with the USB timeout
   raised to at least 8 s. On failure: disconnect, release any bound RFCOMM
   TTY, exit `1`.
5. Identify the robot: `waitForRobotIdentity()` polls the identity request
   every 500 ms until name / app ID / battery have all arrived or its window
   (floored at 10 s) closes — one burst can be lost while the robot boots
   (the USB port bounces on open and Bluetooth goes through the STATE-pin
   reset cycle). The same helper family (`waitForRobotIdentity` /
   `waitForRobotReady`) gates `connect`, `status` and the one-shot commands,
   which wait for the robot to answer before sending anything. The identity
   is printed, with a warning when the battery is below the low-battery
   threshold (`low_battery_threshold` in `config.json`, 50 % by default; the same
   threshold as `control` and the GUI).
6. REPL loop (below).
7. On exit: `commandStop()` if still connected, `disconnect()`, `rfcomm
   release 0` when a TTY was bound.

### REPL loop

```
while true:
    if interactive: readShellLine(prompt, history, line) or break   # Ctrl-D / Ctrl-C
    else: getline(cin, line) or break           # EOF
    strip; skip empty and '#' comment lines
    if not connected (checked under g_mtx): report and break
    build (cmd, desc) from the verb + arguments via the shared builders
        unknown verb → error + hint, continue
    g_finalAck = false
    bt->send(cmd);  print "Sent: <desc>"
    waitUntil(qtApp, 2000ms, g_finalAck)         # best-effort ack wait
    qtApp.processEvents()
```

- Acks: each command waits up to 2 s for the firmware's final ack (`&&F`)
  before accepting the next line, so the robot is never flooded — the same
  pacing `sendOneShotCommand` uses.
- Disconnects are detected through the backend's `onConnectionChanged`
  callback (which mirrors `g_connected`); the loop checks the flag before
  every command.
- Input strategy: interactive lines are read by `readShellLine()`
  (`src/cli/line_editor.cpp`), which puts the terminal in raw mode only while the line
  is typed and restores it before the command runs; piped input keeps a blocking
  `std::getline` in cooked mode. The Qt event loop is pumped by `waitUntil()` while a
  command is in flight, and once more after it completes. While the user idles at the
  prompt nothing is expected from the robot (the protocol is request/response), so a
  deferred disconnect notice (surfaced by the next command) is acceptable. See
  [Command history](#command-history).

### Exit codes

- `0` — session completed (connection established, EOF or `quit`).
- `1` — no paired device / backend error / connection could not be
  established.


## Limitations

- One client at a time: while the shell is connected, the GUI and other CLI
  commands cannot open the robot.
- Disconnect detection while idling at the interactive prompt is deferred to
  the next command (see input strategy above).
- `status` reports the values cached at connect time; it does not re-poll
  the robot in v1.
- Ctrl-C during an interactive session ends the shell cleanly (Zowi stops, the link is
  closed, the terminal restored); during a command it takes effect when the command ends.
- The command history has its own limits: see [Command history](#command-history).


## Testing plan

The CLI has no automated tests (the `ctest` suite covers the Qt-free core
only), so verification is:

1. `./build.sh --cli` compiles cleanly (also spot-check the Qt 5 path is
   unaffected — no new Qt API is used).
2. `ctest --test-dir build` — no core regressions.
3. Manual, with a robot over Bluetooth:
   - `zowi_cli shell` → `gesture happy`, `mouth heart`, `sing 4`,
     `move fw 3 f` (3 fast cycles, then an automatic stop), `stop`, `status`,
     `help`, `quit`.
   - Unknown command and `gesture nope` produce errors without dropping the
     connection.
   - `printf "gesture 3\nmouth 5\n" | zowi_cli shell` runs the batch and
     disconnects at EOF.
   - Commands work back-to-back without reconnect messages between them.
4. Manual, without a robot: `zowi_cli shell` with no session reports
   "No paired device found" and exits `1`.


## Future work: daemon mode

Option C was deferred, not discarded. When needed, the shell provides the
seam:

- Factor command execution out of the REPL into a
  `executeShellCommand(BluetoothApi &, const std::string &line)` function.
- A `shell --daemon` (or `connect --stay`) variant would then replace the
  stdin loop with a Unix-socket listener that feeds lines to the same
  function, plus:
  - a lockfile/socket path under `QStandardPaths::AppDataLocation`,
  - stale-daemon detection and an explicit `disconnect` verb,
  - a policy for GUI/CLI contention over the channel (refuse, or evict).
