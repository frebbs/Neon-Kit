/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 *
 * It walks the level's route (Level.route) to the key, then on through the
 * red door to the exit: where it is on the route comes from where it stands
 * and whether it holds the key. It turns towards where it goes as a mouse
 * would, and the nearest walker it can see is turned to and shot; a barrel in
 * sight, far enough off, is shot first when a walker stands in its blast,
 * and when no walker is in sight. Its
 * numbers are how a player of code behaves, not the game's design.
 * YOUR GAME: teach it the game's goal, so the attract mode and the tests play it.
 * ============================================================================= */
#include "game/demo_bot.h"

#include <SDL3/SDL.h>
#include "core/math.h"
#include "core/tuning.h"

static const float FIGHT_RANGE = 14.0f, AIM_OK = 0.05f, TURN_STEP = 0.1f, ARRIVED = 1.2f;

static float flat_dist(Vec3 a, Vec3 b)
{
    return SDL_sqrtf((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z));
}

/* How far 'p' is from the segment a..b, seen from above. */
static float segment_dist(Vec3 p, Vec3 a, Vec3 b)
{
    const float dx = b.x - a.x, dz = b.z - a.z, len2 = dx * dx + dz * dz;
    const float t = len2 > 0.0f ? SDL_clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / len2, 0.0f, 1.0f) : 0.0f;
    return flat_dist(p, vec3(a.x + dx * t, 0.0f, a.z + dz * t));
}

/* The route's next point: the end of the leg it is nearest, in this stretch
 * (to the key, or from it), or the one after when it has come to that end. */
static Vec3 next_point(const World *w)
{
    const Level *l = &w->level;
    const Vec3 p = w->player.body.pos;
    const bool keyed = keys3_has(w->player.keys, LEVEL_RED_KEY);
    const int first = keyed ? l->route_key : 0, last = keyed ? l->route_count - 1 : l->route_key;
    int leg = first;
    float best = 1e30f;
    for (int i = first; i < last; i++) {
        const float d = segment_dist(p, l->route[i], l->route[i + 1]);
        if (d < best - 0.01f) {
            best = d;
            leg = i;
        }
    }
    int aim = SDL_min(leg + 1, last);
    if (flat_dist(p, l->route[aim]) < ARRIVED) aim = SDL_min(aim + 1, last);
    return l->route[aim];
}

/* The nearest living walker in sight: its chest in *at. False: none. */
static bool pick_target(const World *w, Vec3 eye, Vec3 *at)
{
    float best = FIGHT_RANGE;
    bool found = false;
    for (int i = 0; i < WALKERS3_MAX; i++) {
        const Walker3 *m = &w->walkers.items[i];   /* borrowed: a look into the World, never changed */
        if (!walker3_alive(m)) continue;
        const Vec3 chest = vec3_add(m->body.pos, vec3(0, 1.2f, 0));
        const float d = vec3_length(vec3_sub(chest, eye));
        if (d >= best || !world_open_line(w, eye, chest)) continue;
        best = d;
        *at = chest;
        found = true;
    }
    return found;
}

/* A barrel in sight and far enough not to hurt the bot: its middle in *at.
 * 'near_walker' true: only one with a living walker in its blast. */
static bool pick_barrel(const World *w, Vec3 eye, bool near_walker, Vec3 *at)
{
    const float safe = tune.blast_radius + 1.0f;
    for (int i = 0; i < w->hazards.count; i++) {
        const Barrel3 *b = &w->hazards.barrels[i];   /* borrowed: a look into the World */
        if (!b->active || b->lit) continue;
        const Vec3 c = hazards3_centre(&w->hazards, i);
        const float d = vec3_length(vec3_sub(c, eye));
        if (d < safe || d > FIGHT_RANGE || !world_open_line(w, eye, c)) continue;
        bool walker = false;
        for (int k = 0; k < WALKERS3_MAX && !walker; k++) {
            const Walker3 *m = &w->walkers.items[k];
            walker = walker3_alive(m) && flat_dist(m->body.pos, c) < tune.blast_radius * 0.8f;
        }
        if (near_walker && !walker) continue;
        *at = c;
        return true;
    }
    return false;
}

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    for (int a = 0; a < ACTION_COUNT; a++) {
        in->was_down[a] = in->down[a];
        in->down[a] = false;
    }
    in->mouse_dx = in->mouse_dy = 0.0f;
    for (int a = 0; a < AXIS_COUNT; a++) in->axis[a] = 0.0f;
    if (w->phase == PHASE_GAME_OVER) {
        in->down[ACTION_FIRE] = (tick % 30) == 0;   /* tap FIRE now and then: play again */
    } else if (w->player.alive && w->phase == PHASE_PLAYING) {
        const PmoveBody *b = &w->player.body;
        const Vec3 eye = vec3_add(b->pos, vec3(0, b->eye, 0));
        Vec3 target;
        const bool fight = pick_barrel(w, eye, true, &target) || pick_target(w, eye, &target)
                           || pick_barrel(w, eye, false, &target);
        const Vec3 goal = fight ? target : next_point(w);
        const float err = angle_delta(b->yaw, SDL_atan2f(goal.x - eye.x, goal.z - eye.z));
        const float want_pitch = fight ? -SDL_atan2f(target.y - eye.y, flat_dist(target, eye)) : 0.0f;
        /* Up to TURN_STEP radians a tick, as mouse motion (the rules turn by mouse_dx * mouse_turn). */
        in->mouse_dx = clampf(err, -TURN_STEP, TURN_STEP) / SDL_max(tune.mouse_turn, 1e-5f);
        in->mouse_dy = clampf(want_pitch - b->pitch, -TURN_STEP, TURN_STEP) / SDL_max(tune.mouse_turn, 1e-5f);
        const bool close = fight && flat_dist(target, eye) < 4.0f;
        if (!close && SDL_fabsf(err) < 0.7f) in->axis[AXIS_MOVE_Y] = -1.0f;   /* forward */
        if (close) in->axis[AXIS_MOVE_Y] = 0.6f;                            /* back off a little */
        in->down[ACTION_FIRE] = fight && SDL_fabsf(err) < AIM_OK && SDL_fabsf(want_pitch - b->pitch) < 0.12f;
        /* Hardly moving while it wants to: a hop now and then gets it round a body. */
        if (in->axis[AXIS_MOVE_Y] < 0.0f && pmove3_ground_speed(b) < 0.5f && (tick % 90) < 3) in->down[ACTION_JUMP] = true;
    }
    in->move_x = in->axis[AXIS_MOVE_X];
    in->move_y = in->axis[AXIS_MOVE_Y];
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];
}
