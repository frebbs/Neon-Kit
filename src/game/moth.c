/* =============================================================================
 * game/moth.c: the Lantern Moth's flight (see moth.h)
 * ============================================================================= */

#include "game/moth.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/grid.h"
#include "game/tuning.h"

void moth_swarm_clear(MothSwarm *s)
{
    SDL_zero(*s);
}

int moth_count(const MothSwarm *s)
{
    int n = 0;
    for (int i = 0; i < MOTH_MAX; i++) n += s->moths[i].alive;
    return n;
}

Moth *moth_spawn(MothSwarm *s, Rng *rng, float settle_y, bool harmless)
{
    for (int i = 0; i < MOTH_MAX; i++) {
        Moth *m = &s->moths[i];
        if (m->alive) continue;
        SDL_zero(*m);
        m->alive    = true;
        m->harmless = harmless;
        m->settle_y = settle_y;
        float x = (float)GAME_WIDTH * (0.15f + 0.7f * rng_float01(rng));
        m->centre = vec2(x, (float)(tune.coil_entry_row + 1) * GRID_CELL);
        m->angle  = rng_float01(rng) * 2.0f * SDL_PI_F;
        m->spin   = rng_range(rng, 0, 2) == 0 ? 1.0f : -1.0f;
        m->pos = m->prev_pos = m->centre;
        return m;
    }
    return NULL;
}

/* Moves 'from' towards 'to' by at most 'step'. */
static float approach(float from, float to, float step)
{
    if (from < to) return SDL_min(from + step, to);
    return SDL_max(from - step, to);
}

void moth_update(MothSwarm *s, float target_x, float dt)
{
    for (int i = 0; i < MOTH_MAX; i++) {
        Moth *m = &s->moths[i];
        if (!m->alive) continue;
        m->prev_pos = m->pos;
        if (m->leaving) {
            m->centre.x += m->leave_dir * tune.moth_leave_speed * dt;
        } else {
            bool settled = m->centre.y >= m->settle_y;
            m->centre.y = approach(m->centre.y, m->settle_y, tune.moth_descent * dt);
            /* Drifting after the Pruner: lazily on the way down, keenly once low. */
            if (!m->harmless) m->centre.x = approach(m->centre.x, target_x, tune.moth_drift * (settled ? 1.0f : 0.4f) * dt);
            if (settled) m->hunt += dt;
            if (!m->harmless && m->hunt >= tune.moth_hunt_time) {
                m->leaving   = true;
                m->leave_dir = m->centre.x < (float)GAME_WIDTH * 0.5f ? -1.0f : 1.0f;   /* the nearer side */
            }
        }
        m->angle += m->spin * tune.moth_loop_speed * dt;
        /* A squashed circle (wider than tall): loops, not a spinning top. */
        m->pos = vec2(m->centre.x + SDL_cosf(m->angle) * tune.moth_loop_radius,
                      m->centre.y + SDL_sinf(m->angle) * tune.moth_loop_radius * 0.6f);
        m->pos.y = SDL_min(m->pos.y, (float)GAME_HEIGHT - GRID_CELL * 0.5f);
        float margin = tune.moth_loop_radius + GRID_CELL;
        if (m->centre.x < -margin || m->centre.x > (float)GAME_WIDTH + margin) m->alive = false;   /* gone */
    }
}

void moth_scatter(MothSwarm *s)
{
    for (int i = 0; i < MOTH_MAX; i++) {
        Moth *m = &s->moths[i];
        if (!m->alive || m->leaving) continue;
        m->leaving   = true;
        m->leave_dir = m->centre.x < (float)GAME_WIDTH * 0.5f ? -1.0f : 1.0f;
    }
}

int moth_at(const MothSwarm *s, Vec2 p, float radius)
{
    for (int i = 0; i < MOTH_MAX; i++) {
        const Moth *m = &s->moths[i];
        if (!m->alive) continue;
        Vec2 d = vec2_sub(m->pos, p);
        float reach = m->elite ? radius * tune.elite_scale : radius;   /* an Elite is bigger */
        if (d.x * d.x + d.y * d.y <= reach * reach) return i;
    }
    return -1;
}
