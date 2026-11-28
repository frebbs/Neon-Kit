/* =============================================================================
 * game/layout.c: the starting field and the wave palettes (see layout.h)
 * ============================================================================= */

#include "game/layout.h"

#include <SDL3/SDL.h>
#include "game/grove.h"
#include "game/pruner.h"   /* pruner_lowest_shootable_row */
#include "game/tuning.h"

/* Art direction: colours stay in code. Each pairs a crystal colour with
 * grid and root colours that sit well with it, and none is gold or orange
 * (the lumen and bloom colours). */
static const Palette PALETTES[PALETTE_COUNT] = {
    { "glasswood", true,  { 0.30f, 0.90f, 1.00f, 1 }, { 0.70f, 0.60f, 1.00f, 1 }, { 0.25f, 0.85f, 1.00f, 1 }, { 1.00f, 0.30f, 0.85f, 1 } },
    { "violet",    false, { 0.72f, 0.45f, 1.00f, 1 }, { 1.00f, 0.60f, 0.95f, 1 }, { 0.60f, 0.40f, 1.00f, 1 }, { 0.30f, 0.90f, 1.00f, 1 } },
    { "emerald",   false, { 0.30f, 1.00f, 0.60f, 1 }, { 0.80f, 1.00f, 0.70f, 1 }, { 0.25f, 0.90f, 0.55f, 1 }, { 1.00f, 0.35f, 0.70f, 1 } },
    { "azure",     false, { 0.35f, 0.60f, 1.00f, 1 }, { 0.60f, 0.90f, 1.00f, 1 }, { 0.35f, 0.55f, 1.00f, 1 }, { 0.75f, 0.40f, 1.00f, 1 } },
    { "teal",      false, { 0.20f, 0.90f, 0.82f, 1 }, { 0.60f, 1.00f, 0.95f, 1 }, { 0.20f, 0.80f, 0.75f, 1 }, { 1.00f, 0.40f, 0.55f, 1 } },
    { "frost",     false, { 0.82f, 0.92f, 1.00f, 1 }, { 0.65f, 0.80f, 1.00f, 1 }, { 0.70f, 0.85f, 1.00f, 1 }, { 0.40f, 0.65f, 1.00f, 1 } },
    /* Ember Hollow (2026-11-28): reds and roses, never orange (the bloom's). */
    { "crimson",   false, { 1.00f, 0.25f, 0.30f, 1 }, { 1.00f, 0.60f, 0.65f, 1 }, { 0.85f, 0.20f, 0.25f, 1 }, { 1.00f, 0.40f, 0.80f, 1 } },
    { "rose",      false, { 1.00f, 0.40f, 0.65f, 1 }, { 1.00f, 0.75f, 0.85f, 1 }, { 0.90f, 0.30f, 0.55f, 1 }, { 1.00f, 0.30f, 0.35f, 1 } },
    { "garnet",    false, { 0.85f, 0.25f, 0.55f, 1 }, { 1.00f, 0.55f, 0.75f, 1 }, { 0.70f, 0.20f, 0.45f, 1 }, { 1.00f, 0.45f, 0.45f, 1 } },
    /* Tidelight Reef: teals and violets, underwater. */
    { "lagoon",    false, { 0.15f, 0.95f, 0.85f, 1 }, { 0.55f, 0.75f, 1.00f, 1 }, { 0.15f, 0.70f, 0.75f, 1 }, { 0.65f, 0.40f, 1.00f, 1 } },
    { "abyss",     false, { 0.55f, 0.40f, 1.00f, 1 }, { 0.45f, 1.00f, 0.95f, 1 }, { 0.45f, 0.35f, 0.95f, 1 }, { 0.20f, 0.90f, 0.85f, 1 } },
    { "pearl",     false, { 0.60f, 0.95f, 1.00f, 1 }, { 0.85f, 0.75f, 1.00f, 1 }, { 0.45f, 0.80f, 0.90f, 1 }, { 0.80f, 0.45f, 1.00f, 1 } },
    /* Circuit Orchard: acid greens on black. */
    { "acid",      false, { 0.60f, 1.00f, 0.20f, 1 }, { 0.90f, 1.00f, 0.60f, 1 }, { 0.45f, 0.85f, 0.15f, 1 }, { 0.20f, 1.00f, 0.80f, 1 } },
    { "trace",     false, { 0.25f, 1.00f, 0.55f, 1 }, { 0.70f, 1.00f, 0.85f, 1 }, { 0.20f, 0.80f, 0.45f, 1 }, { 0.70f, 1.00f, 0.25f, 1 } },
    { "signal",    false, { 0.40f, 1.00f, 0.85f, 1 }, { 0.75f, 1.00f, 0.55f, 1 }, { 0.30f, 0.85f, 0.70f, 1 }, { 0.55f, 1.00f, 0.30f, 1 } },
    /* Duskheart: white and pale light (gold stays the lumen's). */
    { "moon",      false, { 0.95f, 0.95f, 1.00f, 1 }, { 1.00f, 0.90f, 0.80f, 1 }, { 0.75f, 0.75f, 0.85f, 1 }, { 1.00f, 0.95f, 0.85f, 1 } },
    { "ivory",     false, { 1.00f, 0.95f, 0.85f, 1 }, { 0.85f, 0.85f, 1.00f, 1 }, { 0.85f, 0.80f, 0.70f, 1 }, { 0.80f, 0.80f, 1.00f, 1 } },
    { "lilac",     false, { 0.85f, 0.75f, 1.00f, 1 }, { 1.00f, 0.95f, 1.00f, 1 }, { 0.70f, 0.60f, 0.90f, 1 }, { 1.00f, 0.95f, 0.90f, 1 } },
};

const Palette *palette_get(int index)
{
    return &PALETTES[SDL_clamp(index, 0, PALETTE_COUNT - 1)];
}

static Color mix_color(Color a, Color b, float k)
{
    return (Color){ a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k, a.a + (b.a - a.a) * k };
}

Palette palette_mix(int from, int to, float k)
{
    const Palette *a = palette_get(from), *b = palette_get(to);
    k = SDL_clamp(k, 0.0f, 1.0f);
    Palette p = *b;   /* a struct copy: name and 'original' from the new palette */
    p.crystal = mix_color(a->crystal, b->crystal, k);
    p.inner   = mix_color(a->inner, b->inner, k);
    p.lattice = mix_color(a->lattice, b->lattice, k);
    p.root    = mix_color(a->root, b->root, k);
    return p;
}

float palette_original_share(int from, int to, float k)
{
    k = SDL_clamp(k, 0.0f, 1.0f);
    float a = palette_get(from)->original ? 1.0f : 0.0f;
    float b = palette_get(to)->original ? 1.0f : 0.0f;
    return a + (b - a) * k;
}

int palette_pick(Rng *rng, int grove, int previous)
{
    const Grove *g = grove_get(grove);
    /* The grove's palettes other than 'previous', then one of them at random. */
    int options[GROVE_PALETTES_MAX], count = 0;
    for (int i = 0; i < g->palette_count; i++) {
        if (g->palettes[i] != previous) options[count++] = g->palettes[i];
    }
    if (count == 0) return g->palettes[0];
    return options[rng_range(rng, 0, count)];   /* rng_range: 'max' is exclusive */
}

CellKind layout_roll_kind(Rng *rng, int grove, int row, bool starting)
{
    grove = SDL_clamp(grove, 0, GROVE_COUNT - 1);
    const bool root = grid_in_root_zone(row);
    /* One roll against a stack of slices: 0..lumen is a lumen, the next
     * slice a bloom, then mirror, then thorn; whatever is left is plain. A
     * kind that isn't allowed here keeps its slice (so the other kinds'
     * shares don't grow) but gives a plain crystal. */
    const float lumen  = tune.grove_lumen_chance[grove];
    const float bloom  = lumen + tune.grove_bloom_chance[grove];
    const float mirror = bloom + tune.grove_mirror_chance[grove];
    const float thorn  = mirror + tune.grove_thorn_chance[grove];
    const float roll = rng_float01(rng);
    if (roll < lumen)  return starting ? CELL_LUMEN : CELL_CRYSTAL;
    if (roll < bloom)  return CELL_BLOOM;
    if (roll < mirror) return root ? CELL_CRYSTAL : CELL_MIRROR;
    if (roll < thorn)  return root ? CELL_CRYSTAL : CELL_THORN;
    return CELL_CRYSTAL;
}

int layout_transmute(Grid *g, Rng *rng, int grove)
{
    int changed = 0;
    grid_clear_barren(g);
    for (int row = 0; row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) {
            const CellKind old = (CellKind)g->cells[row][col];
            if (old == CELL_EMPTY || old == CELL_LUMEN || g->blight[row][col]) continue;
            const CellKind kind = layout_roll_kind(rng, grove, row, false);
            if (kind == old) continue;
            /* Written straight into the arrays, not through grid_set: the
             * crystal keeps the damage it has (up to the new kind's full
             * hit points, which a fresh thorn gets in full). */
            g->cells[row][col] = (Uint8)kind;
            g->hp[row][col]    = kind == CELL_THORN ? (Uint8)grid_full_hp(kind)
                                                    : (Uint8)SDL_min((int)g->hp[row][col], grid_full_hp(kind));
            g->regrow[row][col] = 0;
            g->flash[row][col]  = (Uint8)SDL_clamp(tune.transmute_flash_ticks, 0, 255);
            changed++;
        }
    }
    return changed;
}

void layout_grow(Grid *g, Rng *rng)
{
    grid_clear(g);
    for (int row = tune.coil_entry_row + 1; row <= pruner_lowest_shootable_row(); row++) {
        float density = grid_in_root_zone(row) ? tune.field_density_root : tune.field_density;
        for (int col = 0; col < GRID_COLS; col++) {
            if (rng_float01(rng) >= density) continue;
            /* Most are plain; some glow (lumen), a few are blooms: the first grove's mix. */
            grid_set(g, col, row, layout_roll_kind(rng, 0, row, true));
        }
    }
}
