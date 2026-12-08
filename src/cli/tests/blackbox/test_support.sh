#!/usr/bin/env bash
# Black-box test of `support-bundle`: the zip has the expected entries, the logs of the
# chosen days (and no older ones), and it is still written when there are no logs.
# Runs with throwaway configuration and log folders. The zip stores its files without
# compression, so the names and the log lines can be found in the bytes.
set -euo pipefail
# `grep -q` closes the pipe early; without this the CLI would die with SIGPIPE (flaky under pipefail).
trap '' PIPE

CLI="${ZOWI_CLI:-build/src/cli/zowi_cli}"

fail() { echo "FAIL: $1" >&2; exit 1; }

command -v "$CLI" >/dev/null 2>&1 || fail "zowi_cli not found at $CLI (build it first: ./build.sh --cli)"
[ -f "src/config.json" ] || fail "src/config.json not found; run from the repository root"

TMP_SUPPORT="$(mktemp -d)"
trap 'rm -rf "$TMP_SUPPORT"' EXIT
if command -v cygpath >/dev/null 2>&1; then
    export LOCALAPPDATA="$(cygpath -w "$TMP_SUPPORT")"
else
    export LOCALAPPDATA="$TMP_SUPPORT"
fi
export XDG_DATA_HOME="$TMP_SUPPORT"
export XDG_CONFIG_HOME="$TMP_SUPPORT"

DAY="$(date +%F)"
mkdir -p "$TMP_SUPPORT/ZowiDesktop"
printf '%s\n' "[$DAY 00:00:01.000] ERROR (bt) cli fixture line" > "$TMP_SUPPORT/ZowiDesktop/ZowiCLI-$DAY.log"
printf '%s\n' "[$DAY 00:00:02.000] INFO (gui) gui fixture line" > "$TMP_SUPPORT/ZowiDesktop/ZowiDesktop-$DAY.log"
printf '%s\n' "[2000-01-01 00:00:00.000] INFO (gui) old fixture line" > "$TMP_SUPPORT/ZowiDesktop/ZowiDesktop-2000-01-01.log"

echo "=== Step 1: the bundle has the expected entries and the recent logs only ==="
BUNDLE="$TMP_SUPPORT/bundle.zip"
"$CLI" support-bundle --out "$BUNDLE" >/dev/null || fail "support-bundle failed"
[ -f "$BUNDLE" ] || fail "no bundle file was written"
[ "$(head -c 2 "$BUNDLE")" = "PK" ] || fail "the bundle is not a zip file"
for entry in README.txt version.txt doctor.txt doctor.json config-sources.txt \
             "logs/ZowiCLI-$DAY.log" "logs/ZowiDesktop-$DAY.log"; do
    grep -qa -- "$entry" "$BUNDLE" || fail "the bundle lacks $entry"
done
grep -qa "cli fixture line" "$BUNDLE" || fail "the bundle lacks the content of the CLI log"
grep -qa "gui fixture line" "$BUNDLE" || fail "the bundle lacks the content of the GUI log"
if grep -qa "old fixture line" "$BUNDLE"; then fail "the bundle has a log older than 7 days"; fi
echo "ok: bundle with the expected entries"

echo "=== Step 2: --days 1 leaves out yesterday's logs ==="
YESTERDAY="$(date -d yesterday +%F 2>/dev/null || date -v-1d +%F)"
printf '%s\n' "[$YESTERDAY 00:00:03.000] INFO (gui) yesterday fixture line" \
    > "$TMP_SUPPORT/ZowiDesktop/ZowiDesktop-$YESTERDAY.log"
ONE="$TMP_SUPPORT/one.zip"
"$CLI" support-bundle --days 1 --out "$ONE" >/dev/null || fail "support-bundle --days 1 failed"
grep -qa "gui fixture line" "$ONE" || fail "--days 1 lacks today's log"
if grep -qa "yesterday fixture line" "$ONE"; then fail "--days 1 includes yesterday's log"; fi
echo "ok: --days"

echo "=== Step 3: no log folder yet: the bundle is still written ==="
EMPTY="$(mktemp -d)"
trap 'rm -rf "$TMP_SUPPORT" "$EMPTY"' EXIT
NOLOGS="$TMP_SUPPORT/nologs.zip"
(export LOCALAPPDATA="$EMPTY" XDG_DATA_HOME="$EMPTY"; "$CLI" support-bundle --out "$NOLOGS" >/dev/null) \
    || fail "support-bundle failed without a log folder"
grep -qa "doctor.txt" "$NOLOGS" || fail "the bundle without logs lacks doctor.txt"
echo "ok: bundle without logs"

echo "=== Step 4: --days 0 is refused ==="
RC=0
"$CLI" support-bundle --days 0 --out "$TMP_SUPPORT/zero.zip" >/dev/null 2>&1 || RC=$?
[ "$RC" -ne 0 ] || fail "--days 0 was accepted"
echo "ok: --days 0 refused"

echo "All support bundle tests passed."
