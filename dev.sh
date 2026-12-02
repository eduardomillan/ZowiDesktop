#!/usr/bin/env bash
# Dev loop: clear the QML disk cache, rebuild the GUI and run it.
# The cache is keyed by the binary date, so a rebuild with the same version can
# keep running old QML unless it is removed first (see AGENTS.md).
set -euo pipefail

cd "$(dirname "$0")"

rm -rf "${XDG_CACHE_HOME:-$HOME/.cache}/ZowiDesktop"
./build.sh --gui
exec ./build/src/gui/ZowiDesktop
