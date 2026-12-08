#!/usr/bin/env bash
# Black-box test of the `logs` subcommand and of the CLI's own daily log file.
# Runs against a throwaway log folder (XDG_DATA_HOME on Linux, LOCALAPPDATA on
# Windows), so the user's real ZowiDesktop logs are never read or written.
set -euo pipefail
# `grep -q` closes the pipe early; without this the CLI would die with SIGPIPE (flaky under pipefail).
trap '' PIPE

CLI="${ZOWI_CLI:-build/src/cli/zowi_cli}"

fail() { echo "FAIL: $1" >&2; exit 1; }

command -v "$CLI" >/dev/null 2>&1 || fail "zowi_cli not found at $CLI (build it first: ./build.sh --cli)"
[ -f "src/config.json" ] || fail "src/config.json not found; run from the repository root"

TMP_LOGS="$(mktemp -d)"
trap 'rm -rf "$TMP_LOGS"' EXIT
if command -v cygpath >/dev/null 2>&1; then
    export LOCALAPPDATA="$(cygpath -w "$TMP_LOGS")"
else
    export LOCALAPPDATA="$TMP_LOGS"
fi
export XDG_DATA_HOME="$TMP_LOGS"

DIR="$TMP_LOGS/ZowiDesktop"
DAY="$(date +%F)"
CLI_LOG="$DIR/ZowiCLI-$DAY.log"
GUI_LOG="$DIR/ZowiDesktop-$DAY.log"

echo "=== Step 1: a CLI run creates today's CLI log file ==="
"$CLI" config get zowi_mac_prefix >/dev/null || fail "config get failed"
[ -f "$CLI_LOG" ] || fail "no $CLI_LOG after a CLI run"
echo "ok: $(basename "$CLI_LOG") created at start-up"

echo "=== Step 2: logs --path shows the folder and both file names ==="
PATH_OUT="$("$CLI" logs --path)" || fail "logs --path failed"
grep -qF "Folder: $DIR" <<<"$PATH_OUT" || fail "logs --path does not show the folder"
grep -qF "ZowiCLI-$DAY.log" <<<"$PATH_OUT" || fail "logs --path does not show the CLI file"
grep -qF "ZowiDesktop-$DAY.log" <<<"$PATH_OUT" || fail "logs --path does not show the GUI file"
grep -qF "(not created yet)" <<<"$PATH_OUT" || fail "logs --path does not mark the missing GUI file"
echo "ok: logs --path"

# Fixture lines in the same format the GUI and the CLI write.
printf '%s\n' \
    "[$DAY 00:00:01.000] INFO (gui) gui started" \
    "[$DAY 00:00:05.000] WARN (gui) gui careful" \
    "[$DAY 00:00:09.000] INFO (gui) gui idle" >> "$GUI_LOG"
printf '%s\n' \
    "[$DAY 00:00:03.000] ERROR (bt) cli broke" \
    "    detail of the error" \
    "[$DAY 00:00:04.000] DEBUG (bt) cli noise" >> "$CLI_LOG"

echo "=== Step 3: logs merges both files by time and tags each line ==="
ALL_OUT="$("$CLI" logs)" || fail "logs failed"
grep -qF "[$DAY 00:00:03.000] ERROR (bt) cli broke [cli]" <<<"$ALL_OUT" || fail "logs lacks the CLI error with its tag"
grep -qF "[$DAY 00:00:01.000] INFO (gui) gui started [gui]" <<<"$ALL_OUT" || fail "logs lacks the GUI line with its tag"
FIRST="$(head -n 1 <<<"$ALL_OUT")"
grep -qF "gui started" <<<"$FIRST" || fail "logs is not in time order (first line: $FIRST)"
echo "ok: logs merges both files in time order"

echo "=== Step 4: --errors keeps only warnings and errors, with their continuation lines ==="
ERR_OUT="$("$CLI" logs --errors)" || fail "logs --errors failed"
grep -qF "cli broke" <<<"$ERR_OUT" || fail "--errors lacks the CLI error"
grep -qF "detail of the error" <<<"$ERR_OUT" || fail "--errors lacks the continuation line"
grep -qF "gui careful" <<<"$ERR_OUT" || fail "--errors lacks the GUI warning"
if grep -qF "idle" <<<"$ERR_OUT" || grep -qF "cli noise" <<<"$ERR_OUT"; then
    fail "--errors shows lines that are not warnings or errors"
fi
echo "ok: --errors"

echo "=== Step 5: --source limits the file, --tail limits the lines ==="
GUI_ONLY="$("$CLI" logs --source gui)" || fail "logs --source gui failed"
grep -qF "gui started" <<<"$GUI_ONLY" || fail "--source gui lacks the GUI line"
if grep -qF "cli broke" <<<"$GUI_ONLY"; then fail "--source gui shows CLI lines"; fi
CLI_ONLY="$("$CLI" logs --source cli)" || fail "logs --source cli failed"
grep -qF "cli broke" <<<"$CLI_ONLY" || fail "--source cli lacks the CLI line"
if grep -qF "gui started" <<<"$CLI_ONLY"; then fail "--source cli shows GUI lines"; fi
ONE="$("$CLI" logs --tail 1)" || fail "logs --tail 1 failed"
[ "$(grep -c . <<<"$ONE")" -eq 1 ] || fail "--tail 1 did not show exactly one line"
echo "ok: --source and --tail"

echo "=== Step 6: a day without logs, and a bad day ==="
NONE="$("$CLI" logs --day 1999-01-01)" || fail "logs for a day without logs failed"
grep -qF "No log for 1999-01-01 yet" <<<"$NONE" || fail "missing-day message not shown"
if "$CLI" logs --day "not-a-day" >/dev/null 2>&1; then
    fail "logs accepted an invalid day"
fi
echo "ok: missing day exits cleanly, invalid day fails"

echo "All logs tests passed."
