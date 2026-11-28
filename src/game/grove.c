/* =============================================================================
 * game/grove.c: the five groves (see grove.h)
 * ============================================================================= */

#include "game/grove.h"

#include <SDL3/SDL.h>
#include "game/tuning.h"

/* Art direction (DESIGN.md 3): each grove's palettes are indices into
 * layout.c's PALETTES. Glasswood keeps the six the game had before groves
 * (0 is its own look, the crystal sprite as painted). None of the colours
 * is gold or orange: those are the lumen's and the bloom's in every grove.
 * The last entry is the hint on the grove's first card: what is new in it. */
static const Grove GROVES[GROVE_COUNT] = {
    { "GLASSWOOD", "glasswood", { 0, 1, 2, 3, 4, 5 }, 6,
      { { 0.25f, 0.9f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.85f, 1.0f }, { 0.7f, 0.6f, 1.0f, 1.0f } }, NULL },
    { "EMBER HOLLOW", "ember_hollow", { 6, 7, 8, 2 }, 4,
      { { 1.0f, 0.35f, 0.3f, 1.0f }, { 1.0f, 0.55f, 0.35f, 1.0f }, { 0.95f, 0.3f, 0.6f, 1.0f } },
      "ARMOURED COILS: THE HEAD WEARS A PLATE" },
    { "TIDELIGHT REEF", "tidelight_reef", { 9, 10, 4, 11 }, 4,
      { { 0.2f, 0.95f, 0.85f, 1.0f }, { 0.6f, 0.45f, 1.0f, 1.0f }, { 0.4f, 0.8f, 1.0f, 1.0f } },
      "MIRRORS TURN SHOTS   FADED SEGMENTS LET SHOTS THROUGH" },
    { "CIRCUIT ORCHARD", "circuit_orchard", { 12, 13, 2, 14 }, 4,
      { { 0.55f, 1.0f, 0.3f, 1.0f }, { 0.3f, 1.0f, 0.6f, 1.0f }, { 0.8f, 1.0f, 0.5f, 1.0f } },
      "THORNS ARE ARMOURED   ROOT COILS PASS THROUGH CRYSTALS" },
    { "DUSKHEART", "duskheart", { 15, 16, 5, 17 }, 4,
      { { 1.0f, 0.95f, 0.85f, 1.0f }, { 1.0f, 0.85f, 0.55f, 1.0f }, { 0.8f, 0.8f, 1.0f, 1.0f } },
      "EVERY KIND OF CRYSTAL AND COIL GROWS HERE" },
};

const Grove *grove_get(int index)
{
    return &GROVES[SDL_clamp(index, 0, GROVE_COUNT - 1)];
}

int grove_for_wave(int wave)
{
    int per = SDL_max(tune.wyrm_every, 1);
    return ((SDL_max(wave, 1) - 1) / per) % GROVE_COUNT;
}
