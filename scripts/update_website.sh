#!/usr/bin/env bash
set -euo pipefail

# ──────────────────────────────────────────────────────────────────
# update_website.sh
#
# Regenerates the user guide (the website on the gh-pages branch) from
# the app's current translations and publishes it.
#
#   1. Creates the gh-pages working tree if it does not exist yet
#      (git worktree, next to this repository by default).
#   2. Brings gh-pages up to date (git pull --ff-only).
#   3. Generates the pages (site-src/build.py) with this checkout's i18n/.
#   4. Stops if nothing changed; otherwise lists the changed files and
#      asks before committing and before pushing.
#
# Usage:
#   ./scripts/update_website.sh [options]
#
# Options:
#   --dir PATH      gh-pages working tree (default: ../ZowiDesktop-gh-pages,
#                   or the ZOWI_GHPAGES_DIR environment variable)
#   --no-push       generate and commit, but do not push (check it first
#                   in a browser, then push by hand)
#   --no-commit     only generate; leave the changes uncommitted
#   -m, --message   commit message (default: "Regenerate the user guide")
#   -y, --yes       do not ask: commit and push straight away
#   -h, --help      show this help
#
# See docs/project/WEBSITE_HOWTO.md.
# ──────────────────────────────────────────────────────────────────

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

SITE_DIR="${ZOWI_GHPAGES_DIR:-$(dirname "$PROJECT_DIR")/ZowiDesktop-gh-pages}"
DO_COMMIT=1
DO_PUSH=1
ASSUME_YES=0
MESSAGE="Regenerate the user guide"

usage() { awk 'NR > 4 && /^# ─/ { exit } NR > 4 { sub(/^# ?/, ""); print }' "$0"; }

while [ $# -gt 0 ]; do
    case "$1" in
        --dir)        SITE_DIR="${2:?--dir needs a path}"; shift 2 ;;
        --no-push)    DO_PUSH=0; shift ;;
        --no-commit)  DO_COMMIT=0; DO_PUSH=0; shift ;;
        -m|--message) MESSAGE="${2:?--message needs a text}"; shift 2 ;;
        -y|--yes)     ASSUME_YES=1; shift ;;
        -h|--help)    usage; exit 0 ;;
        *) echo "ERROR: unknown option: $1" >&2; echo "Run with --help to see the options." >&2; exit 2 ;;
    esac
done

ask() {
    [ "$ASSUME_YES" -eq 1 ] && return 0
    local answer
    read -r -p "$1 [y/N] " answer
    [[ "$answer" =~ ^[yYsS]$ ]]
}

cd "$PROJECT_DIR"
git rev-parse --git-dir >/dev/null 2>&1 || { echo "ERROR: $PROJECT_DIR is not a git repository." >&2; exit 1; }

if [ -n "$(git status --porcelain -- i18n)" ]; then
    echo "Note: i18n/ has uncommitted changes; the guide will use them as they are now."
fi

# ── 1. gh-pages working tree ──────────────────────────────────
if [ ! -e "$SITE_DIR" ]; then
    EXISTING="$(git worktree list --porcelain | awk '/^worktree /{w=substr($0,10)} /^branch refs\/heads\/gh-pages$/{print w}')"
    if [ -n "$EXISTING" ]; then
        echo "ERROR: gh-pages is already checked out in $EXISTING" >&2
        echo "Use it: $0 --dir $EXISTING (or set ZOWI_GHPAGES_DIR)." >&2
        exit 1
    fi
    echo "Creating the gh-pages working tree in $SITE_DIR"
    git fetch origin gh-pages
    if git show-ref --verify --quiet refs/heads/gh-pages; then
        git worktree add "$SITE_DIR" gh-pages
    else
        git worktree add --track -b gh-pages "$SITE_DIR" origin/gh-pages
    fi
fi

BRANCH="$(git -C "$SITE_DIR" rev-parse --abbrev-ref HEAD 2>/dev/null || true)"
if [ "$BRANCH" != "gh-pages" ]; then
    echo "ERROR: $SITE_DIR is not a working tree on the gh-pages branch (found: ${BRANCH:-none})." >&2
    exit 1
fi
if [ ! -f "$SITE_DIR/site-src/build.py" ]; then
    echo "ERROR: $SITE_DIR/site-src/build.py not found." >&2
    exit 1
fi

# ── 2. Up to date ─────────────────────────────────────────────
echo "Updating gh-pages…"
git -C "$SITE_DIR" pull --ff-only origin gh-pages

# ── 3. Generate ───────────────────────────────────────────────
python3 "$SITE_DIR/site-src/build.py" --i18n "$PROJECT_DIR/i18n"

# Only the generated site and its sources; never the apt repository.
cd "$SITE_DIR"
PATHS=(docs/index.html docs/assets docs/screenshots site-src)
for d in docs/[a-z][a-z]; do [ -d "$d" ] && PATHS+=("$d"); done

CHANGES="$(git status --porcelain -- "${PATHS[@]}")"
if [ -z "$CHANGES" ]; then
    echo "The website is already up to date: nothing to commit."
    exit 0
fi

echo ""
echo "Changed files:"
echo "$CHANGES"
echo ""
echo "Check it in a browser: xdg-open $SITE_DIR/docs/en/index.html"

[ "$DO_COMMIT" -eq 1 ] || { echo "Left uncommitted (--no-commit)."; exit 0; }

# ── 4. Commit and push ────────────────────────────────────────
if ! ask "Commit these changes on gh-pages?"; then
    echo "Not committed. The changes stay in $SITE_DIR."
    exit 0
fi
git add -- "${PATHS[@]}"
git commit -m "$MESSAGE"

if [ "$DO_PUSH" -eq 0 ]; then
    echo "Committed, not pushed. When it looks right: git -C $SITE_DIR push origin gh-pages"
    exit 0
fi
if ask "Push gh-pages to GitHub (publishes the website)?"; then
    git push origin gh-pages
    echo "Pushed. GitHub Pages publishes it in a minute or two: https://eduardomillan.github.io/ZowiDesktop/"
else
    echo "Not pushed. When ready: git -C $SITE_DIR push origin gh-pages"
fi
