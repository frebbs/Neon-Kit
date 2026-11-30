#!/usr/bin/env bash
# =============================================================================
# tools/check_games.sh: the engine's gate, in one build
#
# Decided 2026-11-30: the compatibility surface is the three STARTERS, not
# every game. An engine change is done when, in one build folder:
#   - the engine's own tests and the example games here build and pass;
#   - each starter (2d, projected, depth) builds and passes as it is, AND as
#     a game GENERATED from it by tools/new_game.py (what a new game gets);
#   - the canary, Neon Bulwark (../8bitGame), builds, passes its tests and
#     (for a pure refactor) plays the same replay fingerprints.
# Every other game on the engine is a sample: allowed to lag, fixed when it is
# next worked on, not part of the gate (NEON_CHECK_GAMES adds one by hand).
# One build folder holds the engine built once for each game (NEON_GAMES
# takes absolute folders), so one ctest run gives one number. Threads:
# NEON_CHECK_JOBS (default 12), for the build and for ctest.
#
#     tools/check_games.sh <build> [<before>]
#
# <build>   a build folder to use (made if missing; Debug, so ASan + UBSan).
# <before>  optional: the <build> folder of an earlier run (on the old code).
#           The replay fingerprints of the two runs are compared, and any
#           difference stops the script. Without it they are only written.
#
# The canary outside this repository is looked for beside it (../8bitGame). Run from a linked git worktree (git worktree add, often
# made somewhere else, such as a temporary folder), "beside it" means beside
# the MAIN working tree: git rev-parse --git-common-dir names the main tree's
# .git folder, and the folder above that tree holds the games. Outside git (a
# copied folder) the engine's own folder is used. NEON_CHECK_GAMES replaces
# that list:
#     NEON_CHECK_GAMES="/path/a;/path/b" tools/check_games.sh <build>
# A missing folder is an error: the gate is only a gate if the canary is in it.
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
outside=${NEON_CHECK_GAMES:-"$beside/8bitGame"}
jobs=${NEON_CHECK_JOBS:-12}
games="sample;arena;rooms;orbit;halls;starters/2d;starters/projected;starters/depth"
IFS=';' read -r -a folders <<< "$outside"
for folder in "${folders[@]}"; do
    [[ -f "$folder/game.cmake" ]] || { echo "check_games: no game at $folder (no game.cmake)" >&2; exit 1; }
    games="$games;$(cd "$folder" && pwd)"
done

# Each starter as a new game made from it: generated afresh into the build
# folder (new_game.py never overwrites, so the old copy goes first).
mkdir -p "$build/generated"
for kind in 2d projected depth; do
    made="$build/generated/$kind"
    rm -rf "$made"
    python3 "$kit/tools/new_game.py" "$made" --kind "$kind" --name "Gate $kind" --id "gate_$kind" --kit "$kit" --no-git > /dev/null
    games="$games;$made"
done

cmake -S "$kit" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Debug "-DNEON_GAMES=$games" > /dev/null
cmake --build "$build" -j "$jobs"
# The replay tools are built on request only (CMakeLists.txt): ask for each.
replays=$(cmake --build "$build" --target help | sed -n 's/^\(neon_[a-z0-9_]*_replay\):.*/\1/p')
for target in $replays; do cmake --build "$build" -j "$jobs" --target "$target"; done
ctest --test-dir "$build" -j "$jobs" --output-on-failure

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
