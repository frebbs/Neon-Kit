/* =============================================================================
 * game/pruner.c: the player's craft and its shots (see pruner.h)
 * ============================================================================= */

#include "game/pruner.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"

PrunerStats pruner_base_stats(void)
{
    return (PrunerStats){
        .speed = tune.pruner_speed, .fire_cooldown = tune.pruner_fire_cooldown, .dash_cooldown = tune.dash_cooldown,
        .shot_speed = tune.shot_speed, .shots = tune.pruner_shots, .fan = 1,
    };
}

void pruner_spawn(Pruner *p, float invuln)
{
    SDL_memset(p, 0, sizeof *p);
    p->stats = pruner_base_stats();   /* (the World overwrites them every tick: craft, upgrades, weapon) */
    /* Bottom centre: the middle of the second row up. */
    p->pos = p->prev_pos = vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT - GRID_CELL * 1.5f);
    p->alive  = true;
    p->invuln = invuln;
    p->facing_x = 1.0f;
}

bool pruner_vulnerable(const Pruner *p)
{
    return p->alive && p->invuln <= 0.0f && p->dash_time <= 0.0f;
}

bool pruner_touches_cell(const Pruner *p, int col, int row)
{
    const float half = tune.pruner_size * 0.5f + tune.pruner_cell_margin;
    const float x0 = (float)col * GRID_CELL, y0 = (float)row * GRID_CELL;
    return p->pos.x + half > x0 && p->pos.x - half < x0 + GRID_CELL &&
           p->pos.y + half > y0 && p->pos.y - half < y0 + GRID_CELL;
}

int pruner_lowest_shootable_row(void)
{
    const float half = tune.pruner_size * 0.5f;
    const float lowest_top = (float)GAME_HEIGHT - SDL_max(tune.pruner_edge_margin, half) - half;   /* its top edge, as low as it goes */
    return (int)SDL_floorf(lowest_top / GRID_CELL) - 1;
}

/* DASH pressed: off it goes the way the stick or keys point (or, with
 * nothing pushed, the way it last moved sideways). */
static void start_dash(Pruner *p, Vec2 move)
{
    float len = vec2_length(move);
    p->dash_dir      = len > 0.1f ? vec2_scale(move, 1.0f / len) : vec2(p->facing_x, 0.0f);
    p->dash_time     = tune.dash_duration;
    p->dash_cooldown = p->stats.dash_cooldown;
    p->dashed        = true;
}

/* True if a square of half-size 'half' centred on 'pos' touches a crystal.
 * The square covers at most four cells, so only its corners need a look. */
static bool touches_crystal(const Grid *g, Vec2 pos, float half)
{
    const float xs[2] = { pos.x - half, pos.x + half };
    const float ys[2] = { pos.y - half, pos.y + half };
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            int col, row;
            if (grid_cell_at(vec2(xs[i], ys[j]), &col, &row) && g->cells[row][col] != CELL_EMPTY) return true;
        }
    }
    return false;
}

/* Moves along ONE axis and undoes the move if it ends inside a crystal.
 * Doing x and y separately lets the Pruner slide along a crystal's side
 * instead of sticking to it. */
static void move_axis(Pruner *p, const Grid *g, Vec2 delta)
{
    const float half = tune.pruner_size * 0.5f;
    Vec2 to = vec2_add(p->pos, delta);
    /* The edge margin is the craft's DRAWN half-size (bigger than its
     * collision square), so it is never drawn half off the screen. */
    const float edge = SDL_max(tune.pruner_edge_margin, half);
    to.x = clampf(to.x, edge, (float)GAME_WIDTH - edge);
    to.y = clampf(to.y, (float)grid_root_row() * GRID_CELL + half, (float)GAME_HEIGHT - edge);
    /* A safety net: if it is ALREADY inside a crystal (which the rules try
     * never to allow), any move is allowed, so it can always get out. */
    if (!touches_crystal(g, to, half) || touches_crystal(g, p->pos, half)) p->pos = to;
}

/* Puts a shot into a free slot of the pool, leaving the prow 'angle'
 * radians off straight up (positive = to the right). False: the pool is full. */
static bool launch_shot(Pruner *p, float angle, bool side)
{
    for (int i = 0; i < PRUNER_SHOT_MAX; i++) {
        Shot *s = &p->shots[i];
        if (s->active) continue;
        /* A compound literal assigns the WHOLE struct, so no field of the
         * shot that used this slot before (bounced, its mirror) is left over. */
        *s = (Shot){ .active = true, .side = side, .dir = SHOT_UP, .mirror_col = -1, .mirror_row = -1, .pierce = p->stats.pierce };
        if (side) s->dir = vec2(SDL_sinf(angle), -SDL_cosf(angle));   /* length 1: sin^2 + cos^2 = 1 */
        s->pos = s->prev_pos = vec2(p->pos.x, p->pos.y - tune.pruner_size * 0.5f);
        return true;
    }
    return false;
}

bool pruner_update(Pruner *p, const Input *in, const Grid *g, float dt)
{
    p->prev_pos = p->pos;
    if (!p->alive) {
        p->dead_time += dt;
        return false;
    }
    p->dashed = false;
    if (p->invuln > 0.0f) p->invuln -= dt;
    if (p->fire_cooldown > 0.0f) p->fire_cooldown -= dt;
    if (p->dash_cooldown > 0.0f) p->dash_cooldown -= dt;

    /* Diagonals aren't faster: a (1, 1) push is scaled back to length 1. */
    Vec2 move = vec2(in->move_x, in->move_y);
    float len = vec2_length(move);
    if (len > 1.0f) move = vec2_scale(move, 1.0f / len);
    if (move.x > 0.1f || move.x < -0.1f) p->facing_x = move.x > 0.0f ? 1.0f : -1.0f;
    if (input_pressed(in, ACTION_DASH) && p->dash_cooldown <= 0.0f) start_dash(p, move);
    float speed = p->stats.speed;
    if (p->dash_time > 0.0f) {   /* dashing: the dash's way at dash speed, whatever is pushed */
        p->dash_time -= dt;
        move  = p->dash_dir;
        speed = tune.dash_speed;
    }
    move_axis(p, g, vec2(move.x * speed * dt, 0.0f));
    move_axis(p, g, vec2(0.0f, move.y * speed * dt));
    p->tilt += (move.x - p->tilt) * SDL_min(1.0f, tune.pruner_tilt_rate * dt);

    /* FIRE held: a shot leaves whenever one is allowed to. Only STRAIGHT
     * shots count against the limit: a fan's side shots fly off to the
     * sides for a long time, and waiting for them would make SPREAD slower
     * than the plain shot. */
    if (!input_down(in, ACTION_FIRE) || p->fire_cooldown > 0.0f) return false;
    if (pruner_shots_straight(p) >= SDL_clamp(p->stats.shots, 1, PRUNER_SHOT_MAX)) return false;
    if (!launch_shot(p, 0.0f, false)) return false;
    /* SPREAD: pairs of side shots, each pair one fan_angle further out. (A
     * full pool just means fewer side shots this time.) */
    for (int k = 1; k <= (p->stats.fan - 1) / 2; k++) {
        launch_shot(p, -(float)k * p->stats.fan_angle, true);
        launch_shot(p, (float)k * p->stats.fan_angle, true);
    }
    p->fire_cooldown = p->stats.fire_cooldown;
    return true;
}

void pruner_update_shots(Pruner *p, float dt)
{
    for (int i = 0; i < PRUNER_SHOT_MAX; i++) {
        Shot *s = &p->shots[i];
        if (!s->active) continue;
        s->prev_pos = s->pos;
        s->pos = vec2_add(s->pos, vec2_scale(s->dir, p->stats.shot_speed * dt));
    }
}

bool pruner_shot_outside(const Shot *s)
{
    return s->pos.y < 0.0f || s->pos.x < 0.0f || s->pos.x > (float)GAME_WIDTH;
}

int pruner_shots_active(const Pruner *p)
{
    int n = 0;
    for (int i = 0; i < PRUNER_SHOT_MAX; i++) n += p->shots[i].active;
    return n;
}

int pruner_shots_straight(const Pruner *p)
{
    int n = 0;
    for (int i = 0; i < PRUNER_SHOT_MAX; i++) n += p->shots[i].active && !p->shots[i].side;
    return n;
}
