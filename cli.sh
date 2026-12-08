#!/usr/bin/env bash
# CLI dev loop: clear the QML disk cache, build the CLI (zowi_cli), then run it
# with the arguments given, e.g.  ./cli.sh session list   or   ./cli.sh --help
# Without arguments it only builds.
# Options for build.sh go in CLI_BUILD_ARGS, e.g.  CLI_BUILD_ARGS="--clean -5" ./cli.sh status
# The QML cache is only used by the GUI, but it is cleared here too, as gui.sh does.
set -euo pipefail

cd "$(dirname "$0")"

rm -rf "${XDG_CACHE_HOME:-$HOME/.cache}/ZowiDesktop"

read -r -a build_args <<< "${CLI_BUILD_ARGS:-}" || true
./build.sh --cli "${build_args[@]}"

if [ "$#" -gt 0 ]; then
    exec ./build/src/cli/zowi_cli "$@"
fi
echo "Built zowi_cli. Run it with arguments, e.g. ./cli.sh status"
