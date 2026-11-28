/* =============================================================================
 * game/grove.h: the five groves (biomes) a game passes through
 *
 * A grove is a stretch of waves with its own look: a painted backdrop, a
 * MID layer of giant trees standing at the screen's sides and a NEAR layer
 * of tendrils hanging from the top (living groves step 2, DESIGN.md 4), its
 * own set of crystal palettes, and the colours of its floating lights.
 * Every tune.wyrm_every waves (after each guardian) the game moves on to the
 * next grove, and after the fifth it starts again at the first.
 *
 * The rules use grove_for_wave (which palettes a wave may take) and the
 * grove's index, which picks its column in the per-grove tuning rows: its
 * CRYSTAL MIX (game/layout.h) and its COIL TYPES (game/world_coils.c). The
 * rest is art direction, so it lives in grove.c, not in tuning.cfg (the
 * layer positions, brightness and motion are tuning values).
 *
 * The images are STREAMED (game/art.h): only the current grove's layers
 * (and the last grove's backdrop while they crossfade) are on the GPU.
 * ============================================================================= */
#pragma once

#include "render/renderer.h"

enum { GROVE_COUNT = 5, GROVE_PALETTES_MAX = 6 };

/* The images of one grove, in this order. */
typedef enum GroveLayer {
    GROVE_FAR,        /* the painted backdrop (opaque, full screen) */
    GROVE_TREE_1,     /* the mid layer: a giant tree, stood at the left */
    GROVE_TREE_2,     /* ... and one at the right */
    GROVE_TENDRIL_1,  /* the near layer: tendrils hanging from the top */
    GROVE_TENDRIL_2,
    GROVE_LAYER_COUNT
} GroveLayer;

typedef struct Grove {
    const char *name;                       /* shown on its first wave's card, e.g. "EMBER HOLLOW" */
    const char *file;                       /* its files' stem, e.g. "ember_hollow" */
    int         palettes[GROVE_PALETTES_MAX];   /* indices into layout.c's palettes; [0] is its own look */
    int         palette_count;
    Color       lights[3];                  /* the backdrop's motes, in the grove's colours */
    const char *hint;                       /* one line on its first wave's card: what is new here (NULL = nothing) */
} Grove;

/* Grove 'index' (clamped to 0..GROVE_COUNT-1). */
const Grove *grove_get(int index);

/* Which grove wave 'wave' is in: waves 1..wyrm_every are the first grove
 * (its guardian is the last of them), and so on, round and round. */
int grove_for_wave(int wave);
