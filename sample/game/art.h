/* =============================================================================
 * game/art.h: the sample game's images
 *
 * Art is a small "asset table": one Texture per ArtId. An image that is
 * missing stays empty and the drawing code falls back to hand-made vector
 * shapes, so the game always runs, even with no asset files at all (the
 * sample game ships none). The soft DOT is made in code (motes, sparks, glows).
 *
 * Ownership: the App owns the Art struct (embedded) and so every GPU texture in
 * it; art_release() must run before the GPU device is destroyed. The game only
 * BORROWS the Art through a const pointer while drawing, and may be given NULL
 * (the headless tests do).
 *
 * (Streaming big images from a worker thread, a 4K sprite switch and video
 * atlases are not in the kit yet: they arrive when a ported game needs them.)
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL.h>
#include "render/texture.h"

typedef enum ArtId {
    ART_SHIP_A,          /* the three craft (game/ship.h) */
    ART_SHIP_B,
    ART_SHIP_C,
    ART_POD,             /* the sample game's drifting target */
    /* Achievement icons, one per AchIcon, IN AchIcon ORDER: the achievements
     * screen finds one as ART_ICON_KILL + icon. No files, so none is drawn. */
    ART_ICON_KILL, ART_ICON_WAVE, ART_ICON_SKILL, ART_ICON_SCORE, ART_ICON_HARD,
    ART_ICON_BOSS, ART_ICON_POWER, ART_ICON_BONUS, ART_ICON_COSMOS, ART_ICON_SHIP,
    /* A soft round dot made in code (motes, sparks): not a file, and drawn even
     * with GRAPHICS = VECTOR. */
    ART_DOT,
    ART_COUNT
} ArtId;

typedef struct Art {
    Texture textures[ART_COUNT];   /* OWNED GPU textures; empty if not loaded */
    bool    sprites_enabled;       /* false: draw everything as vectors (Settings > Graphics) */
    bool    background_enabled;    /* false: no backdrop images (the sample has none) */
} Art;

/* Loads every sprite it can (missing files are logged and skipped) and makes the dot. */
void art_load(Art *art, SDL_GPUDevice *gpu);

/* Releases all textures. Safe on a partly loaded or zeroed Art. */
void art_release(Art *art, SDL_GPUDevice *gpu);

/* The texture for 'id', or NULL when the caller should draw its fallback. */
const Texture *art_get(const Art *art, ArtId id);

/* The soft dot (never NULL once art_load has run), or NULL for a NULL art. */
const Texture *art_dot(const Art *art);
