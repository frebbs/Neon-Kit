/* =============================================================================
 * game/dev.c: the game's own Debug-build scene variable (the engine's
 * GAME_DEV_SCENE hook, named in game/game_info.h)
 *
 * NEON_GAME_VIEW puts the player somewhere worth a steady picture (the
 * README's stills: tools/capture_media.py, docs/media/shots-starter_depth.cfg):
 *   NEON_GAME_VIEW=barrels   in the room, the two barrels and the walker ahead
 *   NEON_GAME_VIEW=key       beside the spawn, looking at the red key
 *   NEON_GAME_VIEW=yard      through the red door (the key held), over the yard
 * Each marks the run cheated (it never counts). Used with NEON_SCENE=play,
 * so no one turns the view away. YOUR GAME: views of its own places.
 * ============================================================================= */
#include "game/world.h"

#include <SDL3/SDL.h>

/* Stands the player at (x, z) looking along 'yaw' (0 north, a quarter turn east), 'pitch' down from level. */
static void put(World *w, float x, float z, float yaw, float pitch)
{
    world_place_player(w, vec3(x, 0.0f, z), yaw);
    w->player.body.pitch = w->player.body.prev_pitch = pitch;
    w->cheated = true;
}

void starter_dev_scene(World *w, int stage)
{
    if (stage != 1) return;   /* 1: after the engine's own variables (NEON_WAVE...) */
    const char *view = SDL_getenv("NEON_GAME_VIEW");   /* borrowed: owned by the environment */
    if (view == NULL) return;
    if (SDL_strcmp(view, "barrels") == 0) {
        put(w, -0.5f, -7.0f, 0.62f, 0.12f);
    } else if (SDL_strcmp(view, "key") == 0) {
        put(w, 0.5f, -8.5f, 1.95f, 0.25f);
    } else if (SDL_strcmp(view, "yard") == 0) {
        w->player.keys = keys3_with(w->player.keys, LEVEL_RED_KEY);
        put(w, 0.0f, 1.5f, 0.0f, -0.04f);
    }
}
