/* =============================================================================
 * game/critters.c: how the Sower, the Blight Wisp and the Weaver move (see
 * critters.h)
 * ============================================================================= */

#include "game/critters.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/grid.h"
#include "game/tuning.h"

float critter_band_top(void)
{
    return (float)(tune.coil_entry_row + 1) * GRID_CELL + GRID_CELL * 0.5f;
}

float critter_band_bottom(void)
{
    return (float)grid_root_row() * GRID_CELL - GRID_CELL * 0.5f;
}

Sower *sower_spawn(CritterSet *s, Rng *rng)
{
    for (int i = 0; i < SOWER_MAX; i++) {
        Sower *o = &s->sowers[i];
        if (o->alive) continue;
        float side = rng_float01(rng) < 0.5f ? -1.0f : 1.0f;
        float x = side < 0.0f ? (float)GAME_WIDTH - GRID_CELL : GRID_CELL;
        *o = (Sower){ .alive = true, .pos = vec2(x, critter_band_top()), .life = tune.sower_life,
                      .drop_timer = tune.sower_drop_gap * (0.5f + 0.5f * rng_float01(rng)) };
        o->prev_pos = o->pos;
        /* Diagonally down and inwards; a little random so two never match. */
        o->vel = vec2(-side * tune.sower_speed * (0.8f + 0.4f * rng_float01(rng)), tune.sower_speed * 0.55f);
        return o;
    }
    return NULL;
}

void sowers_move(CritterSet *s, float dt)
{
    const float left = GRID_CELL * 0.5f, right = (float)GAME_WIDTH - GRID_CELL * 0.5f;
    for (int i = 0; i < SOWER_MAX; i++) {
        Sower *o = &s->sowers[i];
        if (!o->alive) continue;
        o->prev_pos = o->pos;
        o->life -= dt;
        o->pos = vec2_add(o->pos, vec2_scale(o->vel, dt));
        /* Bounce: flip the velocity's sign and put it back inside. */
        if (o->pos.x < left)  { o->pos.x = left;  o->vel.x =  SDL_fabsf(o->vel.x); }
        if (o->pos.x > right) { o->pos.x = right; o->vel.x = -SDL_fabsf(o->vel.x); }
        if (o->life > 0.0f) {
            if (o->pos.y < critter_band_top())    { o->pos.y = critter_band_top();    o->vel.y =  SDL_fabsf(o->vel.y); }
            if (o->pos.y > critter_band_bottom()) { o->pos.y = critter_band_bottom(); o->vel.y = -SDL_fabsf(o->vel.y); }
        } else {
            o->vel.y = -tune.sower_speed;            /* its time is up: away upwards */
            if (o->pos.y < -GRID_CELL * 2.0f) o->alive = false;
        }
    }
}

Wisp *wisp_spawn(CritterSet *s, Rng *rng)
{
    for (int i = 0; i < WISP_MAX; i++) {
        Wisp *o = &s->wisps[i];
        if (o->alive) continue;
        float dir = rng_float01(rng) < 0.5f ? -1.0f : 1.0f;
        float top = critter_band_top() + tune.wisp_amplitude, bottom = critter_band_bottom() - tune.wisp_amplitude;
        float y = top + (bottom - top) * (0.25f + 0.5f * rng_float01(rng));   /* the middle half of the band */
        float x = dir > 0.0f ? -GRID_CELL : (float)GAME_WIDTH + GRID_CELL;
        *o = (Wisp){ .alive = true, .pos = vec2(x, y), .dir = dir, .base_y = y, .phase = rng_float01(rng) * 6.283f };
        o->prev_pos = o->pos;
        return o;
    }
    return NULL;
}

void wisps_move(CritterSet *s, float dt)
{
    for (int i = 0; i < WISP_MAX; i++) {
        Wisp *o = &s->wisps[i];
        if (!o->alive) continue;
        o->prev_pos = o->pos;
        o->phase += dt * tune.wisp_wave_speed;
        o->pos.x += o->dir * tune.wisp_speed * dt;
        o->pos.y  = o->base_y + SDL_sinf(o->phase) * tune.wisp_amplitude;
        if (o->pos.x < -GRID_CELL * 2.0f || o->pos.x > (float)GAME_WIDTH + GRID_CELL * 2.0f) o->alive = false;
    }
}

Weaver *weaver_spawn(CritterSet *s, Rng *rng, int row, int col_a, int col_b)
{
    for (int i = 0; i < WEAVER_MAX; i++) {
        Weaver *o = &s->weavers[i];
        if (o->alive) continue;
        float x = GRID_CELL * 2.0f + rng_float01(rng) * ((float)GAME_WIDTH - GRID_CELL * 4.0f);
        *o = (Weaver){ .alive = true, .state = WEAVER_FLYING, .pos = vec2(x, -GRID_CELL),
                       .row = row, .col_a = col_a, .col_b = col_b };
        o->prev_pos = o->pos;
        return o;
    }
    return NULL;
}

/* The middle of a Weaver's gap: where it spins. */
static Vec2 gap_centre(const Weaver *o)
{
    Vec2 a = grid_cell_center(o->col_a, o->row), b = grid_cell_center(o->col_b, o->row);
    return vec2_scale(vec2_add(a, b), 0.5f);
}

int weavers_move(CritterSet *s, float dt)
{
    int started = 0;
    for (int i = 0; i < WEAVER_MAX; i++) {
        Weaver *o = &s->weavers[i];
        if (!o->alive) continue;
        o->prev_pos = o->pos;
        if (o->state == WEAVER_FLYING) {
            Vec2 to = vec2_sub(gap_centre(o), o->pos);
            float d = vec2_length(to), step = tune.weaver_speed * dt;
            if (d <= step) {
                o->pos = gap_centre(o);
                o->state = WEAVER_SPINNING;
                o->timer = tune.weaver_spin_time;
                started++;
            } else {
                o->pos = vec2_add(o->pos, vec2_scale(to, step / d));
            }
        } else if (o->state == WEAVER_LEAVING) {
            o->pos.y -= tune.weaver_speed * dt;
            if (o->pos.y < -GRID_CELL * 2.0f) o->alive = false;
        }
    }
    return started;
}

int sower_count(const CritterSet *s)
{
    int n = 0;
    for (int i = 0; i < SOWER_MAX; i++) n += s->sowers[i].alive;
    return n;
}

int wisp_count(const CritterSet *s)
{
    int n = 0;
    for (int i = 0; i < WISP_MAX; i++) n += s->wisps[i].alive;
    return n;
}

int weaver_count(const CritterSet *s)
{
    int n = 0;
    for (int i = 0; i < WEAVER_MAX; i++) n += s->weavers[i].alive;
    return n;
}

/* 'elite': an Elite is bigger, so a shot reaches it from further away. */
static bool near(Vec2 a, Vec2 b, float radius, bool elite)
{
    if (elite) radius *= tune.elite_scale;
    Vec2 d = vec2_sub(a, b);
    return d.x * d.x + d.y * d.y <= radius * radius;
}

int sower_at(const CritterSet *s, Vec2 p, float radius)
{
    for (int i = 0; i < SOWER_MAX; i++) {
        if (s->sowers[i].alive && near(s->sowers[i].pos, p, radius, s->sowers[i].elite)) return i;
    }
    return -1;
}

int wisp_at(const CritterSet *s, Vec2 p, float radius)
{
    for (int i = 0; i < WISP_MAX; i++) {
        if (s->wisps[i].alive && near(s->wisps[i].pos, p, radius, s->wisps[i].elite)) return i;
    }
    return -1;
}

int weaver_at(const CritterSet *s, Vec2 p, float radius)
{
    for (int i = 0; i < WEAVER_MAX; i++) {
        if (s->weavers[i].alive && near(s->weavers[i].pos, p, radius, s->weavers[i].elite)) return i;
    }
    return -1;
}

void critters_scatter(CritterSet *s)
{
    for (int i = 0; i < SOWER_MAX; i++) s->sowers[i].life = SDL_min(s->sowers[i].life, 0.0f);
    for (int i = 0; i < WEAVER_MAX; i++) {
        if (s->weavers[i].alive) s->weavers[i].state = WEAVER_LEAVING;
    }
    /* Wisps are already on their way across: they just finish crossing. */
}
