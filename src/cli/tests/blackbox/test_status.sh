#!/usr/bin/env bash
# Black-box test of `status`: the lines of the existing output keep their form, and the
# new lines (transport, situation, last data) say where the connection stands. Runs with a
# throwaway configuration folder and a registered robot on a port that does not exist, so
# no hardware is needed and the answer is "cached".
set -euo pipefail
# `grep -q` closes the pipe early; without this the CLI would die with SIGPIPE (flaky under pipefail).
trap '' PIPE

CLI="${ZOWI_CLI:-build/src/cli/zowi_cli}"

fail() { echo "FAIL: $1" >&2; exit 1; }

command -v "$CLI" >/dev/null 2>&1 || fail "zowi_cli not found at $CLI (build it first: ./build.sh --cli)"
[ -f "src/config.json" ] || fail "src/config.json not found; run from the repository root"

TMP_STATUS="$(mktemp -d)"
trap 'rm -rf "$TMP_STATUS"' EXIT
export XDG_CONFIG_HOME="$TMP_STATUS"
mkdir -p "$TMP_STATUS/ZowiDesktop"

echo "=== Step 1: no robot registered: the output is unchanged ==="
OUT="$("$CLI" status)" || fail "status failed without a robot"
[ "$OUT" = "No Zowi connected." ] || fail "status without a robot printed: $OUT"
echo "ok: No Zowi connected."

echo "=== Step 2: registered robot on a missing port: cached lines, then the new lines ==="
cat > "$TMP_STATUS/ZowiDesktop/ZowiApp.json" <<'JSON'
{
    "activeZowiDeviceAddress": "/dev/zowi-missing-port",
    "activeZowiTransport": "usb",
    "activeZowiName": "Zowi",
    "activeZowiAppId": "1234",
    "activeZowiBattery": 80,
    "wizardDismissed": true
}
JSON
OUT="$("$CLI" status)" || fail "status failed for a registered robot"
# The line form is always checked. The USB transport uses the first serial port the system
# lists, not the saved path: with no serial port at all the answer is the cached one (and
# TransportLost); with a port (for example a robot plugged in) the live answer is shown.
grep -qxF "Zowi connected:" <<<"$OUT" || fail "status lacks the title line"
grep -qE "^  Name: +.+" <<<"$OUT" || fail "status lacks the Name line"
grep -qxF "  Address: /dev/zowi-missing-port" <<<"$OUT" || fail "status lacks the Address line"
grep -qE "^  App ID: +.+" <<<"$OUT" || fail "status lacks the App ID line"
grep -qE "^  Battery: +.+" <<<"$OUT" || fail "status lacks the Battery line"
grep -qxF "  Wizard:  completed" <<<"$OUT" || fail "status lacks the Wizard line"
grep -qxF "  Transport: USB" <<<"$OUT" || fail "status lacks the transport line"
grep -qE "^  Situation: [A-Za-z]+ \(" <<<"$OUT" || fail "status situation line has the wrong form"
grep -qE "^  Last data: " <<<"$OUT" || fail "status lacks the last data line"
if [ -z "$(ls /dev/ttyUSB* /dev/ttyACM* 2>/dev/null || true)" ]; then
    grep -qF "  Situation: TransportLost (" <<<"$OUT" || fail "status does not report TransportLost"
    grep -qxF "  Last data: none in this run" <<<"$OUT" || fail "status does not say that no data came"
    grep -qF "(cached)" <<<"$OUT" || fail "status does not mark the values as cached"
fi
echo "ok: existing lines kept, transport, situation and last data shown"

echo "All status tests passed."
