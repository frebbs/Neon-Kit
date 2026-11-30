/* =============================================================================
 * game/dev.c: the game's own Debug-build scene variable (the engine's
 * GAME_DEV_SCENE hook, named in game/game_info.h)
 *
 * NEON_GAME_VIEW sets up a steady picture (the README's stills:
 * tools/capture_media.py, docs/media/shots-starter_2d.cfg):
 *   NEON_GAME_VIEW=horde    the wave's enemies all in at once, at their gates
 * It marks the run cheated (it never counts). Used with NEON_SCENE=play
 * (no one moves the player), the enemies walk to him round the walls.
 * YOUR GAME: views of its own (Neon Halls' game/dev.c places the player).
 * ============================================================================= */
#include "game/world.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

/* Every enemy still to come brought in now, one at each gate in turn. */
static void horde(World *w)
{
    for (int i = 0; i < ENEMY_MAX && w->enemies_to_spawn > 0 && w->gate_count > 0; i++) {
        if (w->enemies[i].active) continue;
        const Vec2 gate = w->gates[i % w->gate_count];
        w->enemies[i] = (Enemy){ .active = true, .pos = gate, .prev_pos = gate, .hp = tune.enemy_hp, .speed = tune.enemy_speed };
        w->enemies_to_spawn--;
    }
    w->phase = PHASE_PLAYING;   /* no "WAVE n" in the way */
    w->phase_time = 0.0f;
}

void starter_dev_scene(World *w, int stage)
{
    if (stage != 1) return;   /* 1: after the engine's own variables (NEON_WAVE...) */
    const char *view = SDL_getenv("NEON_GAME_VIEW");   /* borrowed: owned by the environment */
    if (view == NULL) return;
    if (SDL_strcmp(view, "horde") != 0) return;
    horde(w);
    w->cheated = true;
}
