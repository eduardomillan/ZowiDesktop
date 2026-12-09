#!/usr/bin/env bash
# Flash the Zowi base firmware onto an Arduino Nano over USB with zowi_cli.
# Tries the new bootloader speed (115200) first and then the old one (57600).
# Usage: scripts/flash_nano.sh [tty] [baud]
#   tty   serial port (default: /dev/ttyUSB0)
#   baud  force one bootloader speed instead of trying both
# Close the app and any serial monitor first: the port must be free.
set -uo pipefail

cd "$(dirname "$0")/.."

TTY="${1:-/dev/ttyUSB0}"
CLI="${ZOWI_CLI:-./build/src/cli/zowi_cli}"

if [ ! -x "$CLI" ]; then
    echo "zowi_cli not found at $CLI (build it or set ZOWI_CLI)" >&2
    exit 1
fi
if [ ! -e "$TTY" ]; then
    echo "Port $TTY not found. Is the Nano plugged in?" >&2
    exit 1
fi

if [ -n "${2:-}" ]; then
    bauds=("$2")
else
    bauds=(115200 57600)
fi

for baud in "${bauds[@]}"; do
    echo "== Flashing $TTY at $baud =="
    if "$CLI" restore --backend usb --tty "$TTY" --baud "$baud"; then
        echo "== Done at $baud =="
        exit 0
    fi
    echo "== Failed at $baud =="
    sleep 2
done

echo "Could not flash the firmware on $TTY." >&2
exit 1
