#!/usr/bin/env bash
# Dev loop: clear the QML disk cache, rebuild the GUI and run it.
# The cache is keyed by the binary date, so a rebuild with the same version can
# keep running old QML unless it is removed first (see AGENTS.md).
set -euo pipefail

cd "$(dirname "$0")"

rm -rf "${XDG_CACHE_HOME:-$HOME/.cache}/ZowiDesktop"
# The window title shows the next patch plus "-dev" (VERSION 0.14.1 -> 0.14.2-dev),
# to tell this run apart from the installed app. Only the title changes.
IFS=. read -r major minor patch < VERSION
export ZOWI_VERSION_LABEL="${major}.${minor}.$((patch + 1))-dev"
./build.sh --gui
exec ./build/src/gui/ZowiDesktop
