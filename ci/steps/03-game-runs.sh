#!/usr/bin/env bash
# The game itself, with no screen: it starts (writing its first-start settings into a folder of its
# own here), draws the menu, starts a game, draws that for a while, and quits cleanly.
# Usage: ci/steps/03-game-runs.sh <build folder>
set -euo pipefail
build="${1:-build}"
game="$build/ucbid"
[ -x "$game" ] || game="$build/ucbid.exe"
[ -x "$game" ] || game="$build/ucbid.app/Contents/MacOS/ucbid"

# a home of its own, so the runner's (or your) real settings are not touched
home="$(mktemp -d)"
export HOME="$home" XDG_DATA_HOME="$home/share" APPDATA="$home"

# (pipefail: the game's own exit code decides; it is 0 only after a clean quit)
"$game" --frames 180 --new-game 2>&1 | tee "$home/game.log"
# On Windows the game is a windowed program whose log goes to the debugger, not to this shell: there
# the exit code alone is the check.
if [ "${OS:-}" != "Windows_NT" ]; then
    grep -q "ran the frames asked for: in a game" "$home/game.log"
fi
echo "the game ran and quit cleanly"
