#!/usr/bin/env bash
# Black-box test of the argument rules of `connect --scan` and `connect -n`. Only the
# combinations that are refused before any Bluetooth access are checked, so no
# hardware is needed. The scan itself is covered by the bt tests (src/cli/tests/bt).
set -euo pipefail
# `grep -q` closes the pipe early; without this the CLI would die with SIGPIPE (flaky under pipefail).
trap '' PIPE

CLI="${ZOWI_CLI:-build/src/cli/zowi_cli}"

fail() { echo "FAIL: $1" >&2; exit 1; }

command -v "$CLI" >/dev/null 2>&1 || fail "zowi_cli not found at $CLI (build it first: ./build.sh --cli)"

echo "=== Step 1: connect --help lists --scan and -n ==="
HELP="$("$CLI" connect --help 2>&1)"
grep -qw -- "--scan" <<<"$HELP" || fail "connect --help lacks --scan"
grep -qw -- "--number" <<<"$HELP" || fail "connect --help lacks --number"
echo "ok: connect --help"

echo "=== Step 2: connect with neither an address nor --scan is refused ==="
RC=0
OUT="$("$CLI" connect 2>&1)" || RC=$?
[ "$RC" -ne 0 ] || fail "connect without an address succeeded"
grep -qF "Give the address of the robot, or use --scan" <<<"$OUT" || fail "connect without an address gives no hint"
echo "ok: connect without address refused"

echo "=== Step 3: --scan and an address together are refused ==="
RC=0
"$CLI" connect B4:9D:0B:32:41:0E --scan >/dev/null 2>&1 || RC=$?
[ "$RC" -ne 0 ] || fail "--scan with an address was accepted"
echo "ok: --scan with an address refused"

echo "=== Step 4: -n without --scan is refused ==="
RC=0
"$CLI" connect -n 2 B4:9D:0B:32:41:0E >/dev/null 2>&1 || RC=$?
[ "$RC" -ne 0 ] || fail "-n without --scan was accepted"
echo "ok: -n needs --scan"

echo "=== Step 5: --scan refuses the USB backend before scanning ==="
RC=0
OUT="$("$CLI" connect --scan --backend usb 2>&1)" || RC=$?
[ "$RC" -ne 0 ] || fail "--scan --backend usb was accepted"
grep -qF -- "--scan works over Bluetooth" <<<"$OUT" || fail "--scan --backend usb gives no reason"
echo "ok: --scan with usb refused"

echo "=== Step 6: -n must be positive ==="
RC=0
"$CLI" connect --scan -n 0 >/dev/null 2>&1 || RC=$?
[ "$RC" -ne 0 ] || fail "-n 0 was accepted"
echo "ok: -n 0 refused"

echo "All connect --scan tests passed."
