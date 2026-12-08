#!/usr/bin/env bash
# Black-box test of `version` and `version --check`. The check needs the network, so
# only the form of its answer is tested: 0 (up to date), 1 (a new version exists) or
# 2 (the check failed, for example offline), each with the matching words.
set -euo pipefail
# `grep -q` closes the pipe early; without this the CLI would die with SIGPIPE (flaky under pipefail).
trap '' PIPE

CLI="${ZOWI_CLI:-build/src/cli/zowi_cli}"

fail() { echo "FAIL: $1" >&2; exit 1; }

command -v "$CLI" >/dev/null 2>&1 || fail "zowi_cli not found at $CLI (build it first: ./build.sh --cli)"

echo "=== Step 1: version prints the same as --version ==="
V_SUB="$("$CLI" version)" || fail "version failed"
V_FLAG="$("$CLI" --version)" || fail "--version failed"
[ -n "$V_SUB" ] || fail "version printed nothing"
[ "$V_SUB" = "$V_FLAG" ] || fail "version ($V_SUB) differs from --version ($V_FLAG)"
echo "ok: version $V_SUB"

echo "=== Step 2: version --check gives 0, 1 or 2 with the matching words ==="
RC=0
OUT="$("$CLI" version --check 2>&1)" || RC=$?
case "$RC" in
    0) grep -qF "Up to date" <<<"$OUT" || fail "exit 0 without 'Up to date'" ;;
    1) grep -qF "A new version is available" <<<"$OUT" || fail "exit 1 without 'A new version is available'" ;;
    2) grep -qE "Could not check|no update source|no version that can be read" <<<"$OUT" \
        || fail "exit 2 without a reason" ;;
    *) fail "version --check exited with $RC (expected 0, 1 or 2)" ;;
esac
echo "ok: version --check exit $RC"

echo "=== Step 3: help documents --check ==="
"$CLI" version --help 2>&1 | grep -qw -- "--check" || fail "version --help lacks --check"
echo "ok: version --help"

echo "All version tests passed."
