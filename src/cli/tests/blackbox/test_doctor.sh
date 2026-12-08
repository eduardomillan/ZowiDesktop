#!/usr/bin/env bash
# Black-box test of `doctor`: it never crashes, exits with 0, 1 or 2, prints every
# group, its JSON has the documented shape, and it works from any folder
# (the defaults, firmware and translations are built into the CLI). Runs with
# throwaway configuration and data folders.
set -euo pipefail
# `grep -q` closes the pipe early; without this the CLI would die with SIGPIPE (flaky under pipefail).
trap '' PIPE

CLI="${ZOWI_CLI:-build/src/cli/zowi_cli}"

fail() { echo "FAIL: $1" >&2; exit 1; }

command -v "$CLI" >/dev/null 2>&1 || fail "zowi_cli not found at $CLI (build it first: ./build.sh --cli)"
[ -f "src/config.json" ] || fail "src/config.json not found; run from the repository root"
CLI_ABS="$(cd "$(dirname "$CLI")" && pwd)/$(basename "$CLI")"

TMP_DOCTOR="$(mktemp -d)"
trap 'rm -rf "$TMP_DOCTOR"' EXIT
if command -v cygpath >/dev/null 2>&1; then
    export APPDATA="$(cygpath -w "$TMP_DOCTOR")"
    export LOCALAPPDATA="$(cygpath -w "$TMP_DOCTOR")"
else
    export APPDATA="$TMP_DOCTOR"
    export LOCALAPPDATA="$TMP_DOCTOR"
fi
export XDG_CONFIG_HOME="$TMP_DOCTOR"
export XDG_DATA_HOME="$TMP_DOCTOR"

echo "=== Step 1: doctor prints every group and exits with 0, 1 or 2 ==="
RC=0
OUT="$("$CLI" doctor)" || RC=$?
[ "$RC" -eq 0 ] || [ "$RC" -eq 1 ] || [ "$RC" -eq 2 ] || fail "doctor exited with $RC (expected 0, 1 or 2)"
grep -qF "zowi_cli doctor" <<<"$OUT" || fail "doctor output lacks its title"
for group in Bluetooth USB Config Data Robot; do
    grep -qx "$group" <<<"$OUT" || fail "doctor output lacks the $group group"
done
grep -qF "bluetooth.adapter" <<<"$OUT" || fail "doctor output lacks bluetooth.adapter"
grep -qF "config.compiled" <<<"$OUT" || fail "doctor output lacks config.compiled"
grep -qF "Exit code $RC." <<<"$OUT" || fail "the summary does not show exit code $RC"
echo "ok: text report, exit code $RC"

echo "=== Step 2: doctor --json has the documented shape and the same exit code ==="
RC_JSON=0
JSON="$("$CLI" doctor --json)" || RC_JSON=$?
[ "$RC_JSON" -eq "$RC" ] || fail "--json exit code $RC_JSON differs from the text one ($RC)"
grep -qF '"schema": 1' <<<"$JSON" || fail "JSON lacks schema 1"
grep -qF "\"exit_code\": $RC" <<<"$JSON" || fail "JSON exit_code is not $RC"
grep -qF '"checks": [' <<<"$JSON" || fail "JSON lacks the checks array"
grep -qF '"id": "data.session"' <<<"$JSON" || fail "JSON lacks data.session"
grep -qF '"level": "' <<<"$JSON" || fail "JSON checks lack a level"
echo "ok: JSON report"

echo "=== Step 3: outside the repository the built-in defaults and firmware are used ==="
OUTSIDE_RC=0
(cd "$TMP_DOCTOR" && "$CLI_ABS" doctor > "$TMP_DOCTOR/outside.txt") || OUTSIDE_RC=$?
[ "$OUTSIDE_RC" -le 2 ] || fail "doctor outside the repository exited with $OUTSIDE_RC"
grep -qF "[OK]   config.compiled" "$TMP_DOCTOR/outside.txt" || fail "doctor outside the repository cannot read the built-in defaults"
grep -qF "[OK]   data.assets" "$TMP_DOCTOR/outside.txt" || fail "doctor outside the repository misses the built-in files"
echo "ok: built-in defaults and files found outside the repository"

echo "=== Step 4: doctor --help documents --json and --network ==="
"$CLI" doctor --help 2>&1 | grep -qw -- "--json" || fail "doctor --help lacks --json"
"$CLI" doctor --help 2>&1 | grep -qw -- "--network" || fail "doctor --help lacks --network"
echo "ok: doctor --help"

echo "=== Step 5: doctor --network adds the Network group and still exits with 0, 1 or 2 ==="
RC_NET=0
OUT_NET="$("$CLI" doctor --network)" || RC_NET=$?
[ "$RC_NET" -eq 0 ] || [ "$RC_NET" -eq 1 ] || [ "$RC_NET" -eq 2 ] || fail "doctor --network exited with $RC_NET"
grep -qx "Network" <<<"$OUT_NET" || fail "doctor --network lacks the Network group"
grep -qF "network.github" <<<"$OUT_NET" || fail "doctor --network lacks network.github"
echo "ok: doctor --network exit $RC_NET"

echo "All doctor tests passed."
