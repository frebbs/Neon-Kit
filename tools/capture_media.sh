#!/usr/bin/env bash
# =============================================================================
# tools/capture_media.sh: records the README's animations and screenshots
#
# Uses the Debug build's own capture (NEON_SNAP, src/core/snap.c): each scene
# is played by the demo bot from a fixed wave, with the game's clock fixed at
# 1/30 s a frame, so every run gives the same footage. Raw frames (about 8 MB
# each) go to a temporary folder and are deleted as soon as they are encoded.
# Every scene runs on a THROWAWAY profile (settings, scores and achievements
# made up below in a temporary folder): your real save files are never touched.
#
#   tools/capture_media.sh [game binary] [output folder]
#   defaults:                build/neon_thicket  docs/media
#
# Needs a Debug build (the capture and scene variables are Debug-only), ffmpeg
# and ImageMagick (magick).
# =============================================================================
set -euo pipefail

GAME=${1:-build/neon_thicket}
OUT=${2:-docs/media}
TMP=${CAPTURE_TMP:-$HOME/.cache/neon_capture}
FPS=30                      # must match SNAP_REC_FPS in src/core/snap.h
ANIM_W=800                  # animation width in pixels (the README column is about 830)
STILL_W=1280                # screenshot width
mkdir -p "$OUT" "$TMP"

# --- the throwaway profiles ---------------------------------------------------
# profile <name> [key=value ...]: a data folder with a made-up save, scores,
# achievements and stats; the extra settings are added to save.cfg.
profile() {
    local name=$1; shift
    local dir="$TMP/profile-$name/neonthicket/neon-thicket"
    rm -rf "$TMP/profile-$name"; mkdir -p "$dir"
    {
        echo "difficulty = 1"; echo "mode = 0"; echo "ship = 0"
        echo "ship_fast_unlocked = 1"; echo "ship_heavy_unlocked = 1"
        echo "sprites = 1"; echo "background = 1"; echo "bloom = 1"; echo "crt = 0"
        echo "fullscreen = 0"; echo "render_native = 0"
        for kv in "$@"; do echo "$kv"; done
    } > "$dir/save.cfg"
    cat > "$dir/scores.cfg" <<'EOF'
daily_date = 20261128
initials = KAT
classic_normal_1 = 184200 25 KAT 1
classic_normal_2 = 126750 21 JOY 0
classic_normal_3 = 98400 16 MAX 2
classic_normal_4 = 61250 11 SAM 0
classic_normal_5 = 40800 8 RIO 1
classic_normal_6 = 22300 6 ZED 0
endless_normal_1 = 142600 18 KAT 0
endless_normal_2 = 70100 12 JOY 2
daily_normal_1 = 52300 9 MAX 0
EOF
    cat > "$dir/achievements.cfg" <<'EOF'
[unlocked]
into_the_thicket = 1
first_cut = 1
clear_cut = 1
untouched = 1
pruning_season = 1
severance = 1
glass_breaker = 1
wyrm_breaker = 1
capsule_collector = 1
surge_protocol = 1
elite_pruning = 1
growth_spurt = 1
[progress]
head_hunter = 31
deep_roots = 0
moth_catcher = 14
EOF
    cat > "$dir/stats.cfg" <<'EOF'
games = 27
games_finished = 25
play_seconds = 21480
total_score = 1843200
best_score = 184200
waves_cleared = 261
best_wave = 25
shots = 41850
misses = 9120
deaths = 74
best_combo = 8
segments = 5120
heads = 702
splits = 940
crystals = 3380
blooms = 212
harvested = 640
guardians = 31
capsules = 188
specials = 96
elites = 41
upgrades = 29
surges = 17
EOF
    echo "$TMP/profile-$name"
}

# --- recording helpers -----------------------------------------------------------
RAWIN=(-f rawvideo -pixel_format bgra -video_size 1920x1080 -framerate $FPS)
# Animated WebP (lossy, quality 75): small, full colour, GitHub shows it like a GIF.
WEBP=(-c:v libwebp -lossless 0 -quality 75 -compression_level 6 -loop 0 -an)

# record <profile dir> <raw file> <start,seconds> [VAR=value ...]: the bot plays, the frames are saved
record() {
    local prof=$1 raw=$2 rec=$3; shift 3
    echo "== recording $rec $*" >&2
    env XDG_DATA_HOME="$prof" NEON_SNAP="${raw%.raw}" NEON_SNAP_REC="$rec" "$@" "$GAME" 2>&1 | grep -E 'Snap:' >&2 || true
}

# clip <name> <profile> <start,seconds> [VAR=value ...]: an animation
clip() {
    local name=$1 prof=$2 rec=$3; shift 3
    local raw="$TMP/$name.raw"
    record "$prof" "$raw" "$rec" "$@"
    ffmpeg -y -v error "${RAWIN[@]}" -i "$raw" -vf "scale=$ANIM_W:-1:flags=lanczos" "${WEBP[@]}" "$OUT/$name.webp"
    rm -f "$raw"
}

# shot <name> <profile> <seconds> [VAR=value ...]: a screenshot (one frame, at that time)
shot() {
    local name=$1 prof=$2 at=$3; shift 3
    echo "== shot $name" >&2
    env XDG_DATA_HOME="$prof" NEON_SNAP="$TMP/$name" NEON_SNAP_AT="$at" "$@" "$GAME" >/dev/null 2>&1 || true
    magick -size 1920x1080 -depth 8 "bgra:$TMP/${name}_$at.raw" -resize "${STILL_W}x" -quality 90 "$OUT/$name.jpg"
    rm -f "$TMP/${name}_$at.raw"
}

# compare <name> <start,seconds> [VAR=value ...]: sprites | vectors, side by side (same seeds: frame for frame)
compare() {
    local name=$1 rec=$2; shift 2
    record "$SPRITES" "$TMP/$name-s.raw" "$rec" "$@"
    record "$VECTORS" "$TMP/$name-v.raw" "$rec" "$@"
    local half=$((ANIM_W * 5 / 8))
    ffmpeg -y -v error "${RAWIN[@]}" -i "$TMP/$name-s.raw" "${RAWIN[@]}" -i "$TMP/$name-v.raw" \
        -filter_complex "[0]scale=$half:-1:flags=lanczos[s];[1]scale=$half:-1:flags=lanczos[v];[s][v]hstack" "${WEBP[@]}" "$OUT/$name.webp"
    rm -f "$TMP/$name-s.raw" "$TMP/$name-v.raw"
}

SPRITES=$(profile sprites)
VECTORS=$(profile vectors sprites=0)
CRT=$(profile crt crt=1)
AID=$(profile aid colour_aid=1)

# --- the clips ----------------------------------------------------------------------
BOT=(NEON_SCENE=bot NEON_NO_DEMO_LABEL=1)
clip gameplay        "$SPRITES" 4,6  "${BOT[@]}" NEON_WAVE=2
clip boss-wyrm       "$SPRITES" 3,6  "${BOT[@]}" NEON_WAVE=5
clip power-ups       "$SPRITES" 2,6  "${BOT[@]}" NEON_WAVE=8 NEON_GIFTS=6
clip endless         "$SPRITES" 3,6  "${BOT[@]}" NEON_MODE=endless NEON_MODIFIER=dark NEON_WAVE=7
compare sprites-vs-vectors 3,6 "${BOT[@]}" NEON_WAVE=10

# --- the screenshots ------------------------------------------------------------------
shot title         "$SPRITES" 3
shot launch        "$SPRITES" 2 NEON_SCENE=launch
shot how-to-play   "$SPRITES" 2 NEON_SCENE=howto NEON_HOWTO_PAGE=3
shot how-to-drops  "$SPRITES" 2 NEON_SCENE=howto NEON_HOWTO_PAGE=5
shot achievements  "$SPRITES" 2 NEON_SCENE=achievements
shot stats         "$SPRITES" 2 NEON_SCENE=achievements NEON_STATS=1
shot high-scores   "$SPRITES" 2 NEON_SCENE=scores
shot guardian-5 "$SPRITES" 14 "${BOT[@]}" NEON_WAVE=5
shot guardian-10 "$SPRITES" 9 "${BOT[@]}" NEON_WAVE=10
shot guardian-15 "$SPRITES" 10 "${BOT[@]}" NEON_WAVE=15
shot guardian-20 "$SPRITES" 9 "${BOT[@]}" NEON_WAVE=20
shot guardian-25 "$SPRITES" 9 "${BOT[@]}" NEON_WAVE=25
for w in 2 6 11 16 21; do shot "grove-$w" "$SPRITES" 6 "${BOT[@]}" NEON_WAVE=$w; done
shot sprites       "$SPRITES" 6 "${BOT[@]}" NEON_WAVE=12
shot vectors       "$VECTORS" 6 "${BOT[@]}" NEON_WAVE=12
shot crt           "$CRT"     6 "${BOT[@]}" NEON_WAVE=12
shot colour-aid    "$AID"     6 "${BOT[@]}" NEON_WAVE=12
shot surge         "$SPRITES" 6 "${BOT[@]}" NEON_WAVE=8 NEON_GIFTS=6

echo "done: $(du -sh "$OUT" | cut -f1) in $OUT" >&2
