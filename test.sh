#!/usr/bin/env bash
# Test loop: clear the QML disk cache, rebuild everything and run the tests.
set -euo pipefail

cd "$(dirname "$0")"

rm -rf "${XDG_CACHE_HOME:-$HOME/.cache}/ZowiDesktop"
./build.sh
cmake --build build   # build.sh only builds the GUI and CLI targets: this builds the tests too
ctest --test-dir build --output-on-failure
