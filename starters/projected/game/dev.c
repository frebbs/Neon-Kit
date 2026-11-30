/* =============================================================================
 * game/dev.c: the game's own Debug-build scene variable (the engine's
 * GAME_DEV_SCENE hook, named in game/game_info.h)
 *
 * NEON_GAME_VIEW sets up a steady picture (the README's stills:
 * tools/capture_media.py, docs/media/shots-starter_projected.cfg):
 *   NEON_GAME_VIEW=swarm    the wave's drones all in at once, in an arc
 *                           ahead of the player, who looks north at them
 * It marks the run cheated (it never counts). Used with NEON_SCENE=play
 * (no one turns the view), the drones close in. YOUR GAME: views of its own.
 * ============================================================================= */
#include "game/world.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

void starter_dev_scene(World *w, int stage)
{
    if (stage != 1) return;   /* 1: after the engine's own variables (NEON_WAVE...) */
    const char *view = SDL_getenv("NEON_GAME_VIEW");   /* borrowed: owned by the environment */
    if (view == NULL || SDL_strcmp(view, "swarm") != 0) return;
    const int n = SDL_min(w->drones_to_spawn, DRONE_MAX);
    for (int i = 0; i < n; i++) {
        /* Spread over a quarter turn either side of north, at two distances. */
        const float a = (n > 1 ? (float)i / (float)(n - 1) - 0.5f : 0.0f) * SDL_PI_F * 0.5f;
        const float r = tune.arena_half * ((i % 2) == 0 ? 0.55f : 0.75f);
        const Vec3 at = vec3(SDL_sinf(a) * r, tune.drone_height, SDL_cosf(a) * r);
        w->drones[i] = (Drone){ .active = true, .pos = at, .prev_pos = at, .phase = (float)i, .speed = tune.drone_speed };
    }
    w->drones_to_spawn -= n;
    w->player.yaw = w->player.prev_yaw = 0.0f;   /* north */
    w->player.pitch = w->player.prev_pitch = -0.05f;
    w->phase = PHASE_PLAYING;   /* no "WAVE n" in the way */
    w->phase_time = 0.0f;
    w->cheated = true;
}
