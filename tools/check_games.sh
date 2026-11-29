#!/usr/bin/env bash
# =============================================================================
# tools/check_games.sh: build and test every game on this engine, in one build
#
# An engine change is done only when the example games AND the games built on
# the engine from their own repositories still build, pass their tests and
# (for a pure refactor) play the same replay fingerprints. This script is that
# gate as one command: one build folder holds the engine built once for each
# game (NEON_GAMES takes absolute folders), so one ctest run gives one number.
#
#     tools/check_games.sh <build> [<before>]
#
# <build>   a build folder to use (made if missing; Debug, so ASan + UBSan).
# <before>  optional: the <build> folder of an earlier run (on the old code).
#           The replay fingerprints of the two runs are compared, and any
#           difference stops the script. Without it they are only written.
#
# The games outside this repository are looked for beside it (the folders
# CLAUDE.md names). Run from a linked git worktree (git worktree add, often
# made somewhere else, such as a temporary folder), "beside it" means beside
# the MAIN working tree: git rev-parse --git-common-dir names the main tree's
# .git folder, and the folder above that tree holds the games. Outside git (a
# copied folder) the engine's own folder is used. NEON_CHECK_GAMES replaces
# that list:
#     NEON_CHECK_GAMES="/path/a;/path/b" tools/check_games.sh <build>
# A missing folder is an error: the gate is only a gate if every game is in it.
# Fingerprints land in <build>/fingerprints/<id>.txt, one file a game that
# has a replay tool (game.cmake: NEON_GAME_TOOLS replay).
# =============================================================================
set -euo pipefail

if [[ $# -lt 1 ]]; then
    sed -n '/^#     tools/p' "$0" >&2
    exit 2
fi
kit=$(cd "$(dirname "$0")/.." && pwd)
build=$1
before=${2:-}

# The folder that holds the engine's sibling games. In the main working tree
# the common .git is $kit/.git, so this is $kit/..; in a linked worktree it is
# the folder above the main tree, wherever the worktree itself lives.
beside="$kit/.."
if common=$(git -C "$kit" rev-parse --path-format=absolute --git-common-dir 2> /dev/null); then
    beside=$(dirname "$(dirname "$common")")
fi
outside=${NEON_CHECK_GAMES:-"$beside/neon-thicket;$beside/8bitGame;$beside/lander;$beside/3dFpvShooter"}
games="sample;arena;rooms;orbit;halls;starters/2d;starters/projected;starters/depth"
IFS=';' read -r -a folders <<< "$outside"
for folder in "${folders[@]}"; do
    [[ -f "$folder/game.cmake" ]] || { echo "check_games: no game at $folder (no game.cmake)" >&2; exit 1; }
    games="$games;$(cd "$folder" && pwd)"
done

cmake -S "$kit" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Debug "-DNEON_GAMES=$games" > /dev/null
cmake --build "$build"
# The replay tools are built on request only (CMakeLists.txt): ask for each.
replays=$(cmake --build "$build" --target help | sed -n 's/^\(neon_[a-z0-9_]*_replay\):.*/\1/p')
for target in $replays; do cmake --build "$build" --target "$target"; done
ctest --test-dir "$build" --output-on-failure

# The replay fingerprints. Each tool runs in its game's own build folder, where
# its data files were copied.
mkdir -p "$build/fingerprints"
status=0
for tool in "$build"/*/neon_*_replay; do
    [[ -e "$tool" ]] || continue
    id=$(basename "$(dirname "$tool")")
    (cd "$(dirname "$tool")" && "./$(basename "$tool")") > "$build/fingerprints/$id.txt"
    echo "check_games: $id: $(wc -l < "$build/fingerprints/$id.txt") replay lines"
    if [[ -n "$before" ]]; then
        if ! diff -u "$before/fingerprints/$id.txt" "$build/fingerprints/$id.txt"; then
            echo "check_games: $id plays differently from $before" >&2
            status=1
        fi
    fi
done
exit $status
