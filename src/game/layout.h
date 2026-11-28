/* =============================================================================
 * game/layout.h: the starting field, and each wave's colours
 *
 * As in the classic games, the FIELD STAYS from wave to wave: crystals left
 * by shot segments, sprouts and damage all carry over, and the field builds
 * up over a game. Only its COLOURS change (the author's choice, 2026-11-27):
 * every wave after the first takes a new PALETTE at random, never the same
 * as the wave before. Wave 1 (and every guardian wave) is in Glasswood's own.
 *
 * A palette recolours the plain crystals, the lattice and the root zone.
 * Lumen (gold) and bloom (orange) keep their colours in every palette, so
 * they always read at a glance. The rules only store World.palette; the
 * colours are art direction, so they live in layout.c, not in tuning.cfg.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/rng.h"
#include "game/grid.h"
#include "render/renderer.h"

typedef struct Palette {
    const char *name;
    bool  original;          /* use the crystal sprite as drawn (Glasswood), not the tinted mono one */
    Color crystal, inner;    /* plain crystals: outline (and the sprite's tint), vector core */
    Color lattice, root;     /* the grid lines; the root zone's wash and vine */
} Palette;

enum { PALETTE_COUNT = 18 };   /* Glasswood's 6, then 3 more for each other grove (game/grove.c) */

/* A new game's field: empties the grid and scatters crystals in the first
 * grove's mix (mostly plain, some lumen, a few bloom) from the row under
 * the Coils' entry row down to the lowest row the Pruner can shoot; thinner
 * in the root zone. */
void layout_grow(Grid *g, Rng *rng);

/* EACH GROVE HAS ITS OWN CRYSTAL MIX (M6): the share of lumen, bloom, mirror
 * and thorn crystals, one tuning row per kind with a column per grove
 * (tune.grove_*_chance). This rolls the kind of ONE crystal for 'grove' in
 * 'row'. 'starting' is the field a game begins with; a crystal that grows
 * later (a shot segment, a sprout, a seed) is never a lumen: lumens are
 * found and protected, not farmed. Mirrors and thorns never grow in the
 * root zone: the Pruner's shots can't clear a mirror, and it would be walled
 * in. One roll decides, so every caller uses the random stream the same way. */
CellKind layout_roll_kind(Rng *rng, int grove, int row, bool starting);

/* A NEW GROVE BEGINS. The field stays (layout.h's first paragraph), so the
 * crystals already standing TRANSMUTE: every one that isn't a lumen (and
 * isn't blighted) is rolled again in the new grove's mix, keeping its
 * damage, and flashes if its kind changed. The count of crystals stays the
 * same. Barren squares may grow again. Returns how many changed kind. */
int layout_transmute(Grid *g, Rng *rng, int grove);

/* A random palette for the next wave from grove 'grove's set, never
 * 'previous' (unless the set has only that one). */
int palette_pick(Rng *rng, int grove, int previous);

const Palette *palette_get(int index);

/* Drawing only: the colours part way from palette 'from' to 'to' ('k' 0..1:
 * 0 = all 'from'). The result's 'original' is 'to's; how much of the
 * original (Glasswood) crystal sprite should show is palette_original_share.
 * Returned by value: a Palette is a small struct of numbers (and a name
 * pointing at a string literal, which lives for the whole program). */
Palette palette_mix(int from, int to, float k);
float   palette_original_share(int from, int to, float k);
