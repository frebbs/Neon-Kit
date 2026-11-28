/* =============================================================================
 * render/art.h: a game's images, by name, each with a vector fallback
 *
 * A game lists its images in ONE file, game/art.def (part of its manifest):
 *
 *     GAME_ART(WALKER, "assets/sprites/walker.png")   -> the id ART_WALKER
 *
 * and draws a thing like this:
 *
 *     const Texture *tex = art_get(art, ART_WALKER);
 *     if (tex != NULL) renderer_sprite(r, tex, pos, w, h, 0.0f, white);
 *     else             ...its vector shape...
 *
 * art_get returns NULL when the file is not there, or when the player set
 * GRAPHICS to VECTOR, so EVERYTHING HAS A VECTOR SHAPE and a game runs with
 * no image files at all. That is how the engine and its example games ship;
 * a game adds pictures one at a time while it is being built, by dropping a
 * PNG at the listed path. The files are found next to the executable (the
 * build copies the game's assets/ folders there).
 *
 * Besides the game's own, every game has ten ACHIEVEMENT ICONS (optional
 * files assets/sprites/icon_<name>.png) and the soft DOT, made in code, that
 * particles and glows use.
 *
 * An image may be a STRIP of animation frames side by side: see art_strip.
 *
 * Ownership: the App owns the Art struct (embedded) and so every GPU texture
 * in it; art_release() must run before the GPU device is destroyed. A game
 * only BORROWS the Art through a const pointer while drawing, and may be
 * given NULL (the headless tests do): art_get then returns NULL.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL.h>
#include "core/math.h"
#include "render/renderer.h"
#include "render/texture.h"

typedef enum ArtId {
    /* The game's own images: each GAME_ART line of game/art.def becomes one id here. */
#define GAME_ART(id, path) ART_##id,
#include "game/art.def"
#undef GAME_ART
    /* Achievement icons, one per AchIcon, IN AchIcon ORDER: the achievements
     * screen finds one as ART_ICON_KILL + icon. */
    ART_ICON_KILL, ART_ICON_WAVE, ART_ICON_SKILL, ART_ICON_SCORE, ART_ICON_HARD,
    ART_ICON_BOSS, ART_ICON_POWER, ART_ICON_BONUS, ART_ICON_COSMOS, ART_ICON_SHIP,
    /* A soft round dot made in code (motes, sparks): not a file, and drawn
     * even with GRAPHICS = VECTOR. */
    ART_DOT,
    ART_COUNT
} ArtId;

typedef struct Art {
    Texture textures[ART_COUNT];   /* OWNED GPU textures; empty if not loaded */
    bool    sprites_enabled;       /* false: draw everything as vectors (Settings > Graphics) */
    bool    background_enabled;    /* false: no backdrop images */
    int     loaded;                /* how many image files were found */
} Art;

/* Loads every listed image that exists (a missing one is simply not there:
 * one log line says how many were found) and makes the dot. */
void art_load(Art *art, SDL_GPUDevice *gpu);

/* Releases all textures. Safe on a partly loaded or zeroed Art. */
void art_release(Art *art, SDL_GPUDevice *gpu);

/* The texture for 'id', or NULL when the caller should draw its vector
 * shape (no file, sprites switched off, or 'art' is NULL). */
const Texture *art_get(const Art *art, ArtId id);

/* The soft dot (never NULL once art_load has run), or NULL for a NULL art. */
const Texture *art_dot(const Art *art);

/* The path art_load reads 'id' from ("assets/sprites/walker.png"), or NULL
 * for the dot and for an id out of range. For tools and tests. */
const char *art_path(ArtId id);

/* ---- Animation strips --------------------------------------------------------
 * An animated sprite is ONE image with its frames side by side, all the same
 * size, the first on the left. */

/* Which frame shows 'time' seconds into an animation of 'frames' frames
 * played at 'fps' frames a second: it comes round again if 'loop', else it
 * stops on the last frame. A pure function: the same time, the same frame. */
int art_strip_frame(float time, int frames, float fps, bool loop);

/* Draws frame 'frame' (0 = the leftmost) of a strip of 'frames' frames,
 * centred on 'center', 'w' x 'h' units, multiplied by 'tint'. Does nothing
 * if 'tex' is NULL or not loaded. */
void art_strip_draw(Renderer *r, const Texture *tex, int frames, int frame, Vec2 center, float w, float h, Color tint);
