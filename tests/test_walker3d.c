/* =============================================================================
 * tests/test_walker3d.c: the walkers (systems/walker3d.h), with no window
 *
 * A tiny level of brushes (a floor, and a wall with a gap at one end) and
 * its walking map (systems/nav3d.h), answered through the callbacks a game
 * gives: the walker idles and wanders while there is no one about; it gives
 * chase to a target it sees, goes ROUND the wall by the map, reaches the
 * target, swings and lands a blow (an event with its damage); a hit hurts
 * it and enough kills it; two pools from the same seeds play the same; two
 * walkers on one spot are pushed apart. Names carry a wk_ prefix (this test
 * is built with every game); the map is big, so it is static.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "physics/brush3d.h"
#include "systems/walker3d.h"

static const float WK_TICK = 1.0f / 60.0f;

typedef struct WkLevel {
    Brush3 brushes[4];
    int    count;
} WkLevel;

static WkLevel wk_level;
static Nav3d   wk_nav;

static void wk_trace(void *user, Vec3 start, Vec3 end, Vec3 half, Trace3 *out)
{
    const WkLevel *l = user;
    brush3_trace_begin(out);
    for (int i = 0; i < l->count; i++) {
        if (brush3_trace_may_touch(&l->brushes[i], start, end, half)) brush3_trace_clip(out, &l->brushes[i], i, start, end, half);
    }
    brush3_trace_finish(out, start, end);
}

static void wk_nav_trace(void *user, Vec3 start, Vec3 end, Vec3 half, Nav3dTrace *out)
{
    Trace3 t;
    wk_trace(user, start, end, half, &t);
    *out = (Nav3dTrace){ t.fraction, t.start_solid, t.end, t.normal };
}

static int wk_floors(void *user, float x, float z, float min_normal_y, float *tops, int max)
{
    const WkLevel *l = user;
    (void)min_normal_y;
    int n = 0;
    for (int i = 0; i < l->count && n < max; i++) {
        const Brush3 *b = &l->brushes[i];
        if (x >= b->mins.x && x <= b->maxs.x && z >= b->mins.z && z <= b->maxs.z) tops[n++] = b->maxs.y;
    }
    return n;
}

/* A floor 30 x 30 m; a wall across z = 0 from x = -15 to x = 9 (the gap is at x 9..15). */
static void wk_build(void)
{
    wk_level.count = 0;
    brush3_box(&wk_level.brushes[wk_level.count++], vec3(-15, -1, -15), vec3(15, 0, 15), 0);
    brush3_box(&wk_level.brushes[wk_level.count++], vec3(-15, 0, -0.3f), vec3(9, 3, 0.3f), 0);
    Nav3dConfig cfg = nav3d_config_default();
    cfg.lo_x = -15;
    cfg.lo_z = -15;
    cfg.hi_x = 15;
    cfg.hi_z = 15;
    cfg.half = vec3(0.4f, 0.9f, 0.4f);
    const Nav3dWorld nw = { .user = &wk_level, .trace = wk_nav_trace, .floors = wk_floors };
    nav3d_build(&wk_nav, &cfg, &nw);
}

static Walker3World wk_world(const PmoveTuning *t, bool nav)
{
    return (Walker3World){ .move = { wk_trace, &wk_level }, .tuning = t, .nav = nav ? &wk_nav : NULL };
}

static int wk_events(const Walkers3 *ws, Walker3EventKind kind)
{
    int n = 0;
    for (int i = 0; i < ws->event_count; i++) n += ws->events[i].kind == kind ? 1 : 0;
    return n;
}

static void test_idle_and_wander(void)
{
    static Walkers3 ws;
    const PmoveTuning t = pmove3_default_tuning();
    const Walker3World w = wk_world(&t, true);
    walkers3_init(&ws, NULL);
    const int i = walkers3_spawn(&ws, 0, vec3(-5, 0, -5), 0.0f, 42, &t);
    CHECK(i == 0 && ws.items[i].state == WALKER3_IDLE && ws.items[i].health == ws.kinds[0].health);
    bool wandered = false;
    for (int k = 0; k < 60 * 12; k++) {
        walkers3_tick(&ws, &w, vec3(0, 0, 0), false, WK_TICK);
        wandered = wandered || ws.items[i].state == WALKER3_WANDER;
    }
    const Walker3 *m = &ws.items[i];
    const float dx = m->body.pos.x + 5.0f, dz = m->body.pos.z + 5.0f;
    CHECK(wandered && SDL_sqrtf(dx * dx + dz * dz) <= ws.kinds[0].wander_radius + 1.0f);
    CHECK(m->state != WALKER3_CHASE && m->body.pos.y > -0.1f && m->body.pos.y < 0.1f);
}

/* Spawned behind the wall, the target in front: it goes round by the gap and strikes. */
static int wk_chase(Walkers3 *ws, const Walker3World *w, Vec3 target, int *swings, int *hits)
{
    *swings = *hits = 0;
    int reached = -1;
    for (int k = 0; k < 60 * 30; k++) {
        walkers3_tick(ws, w, target, true, WK_TICK);
        *swings += wk_events(ws, WALKER3_EV_SWING);
        *hits += wk_events(ws, WALKER3_EV_HIT);
        const Vec3 p = ws->items[0].body.pos;
        if (reached < 0 && SDL_sqrtf((p.x - target.x) * (p.x - target.x) + (p.z - target.z) * (p.z - target.z)) < 1.6f) reached = k;
    }
    return reached;
}

static void test_chase_round_the_wall(void)
{
    static Walkers3 ws;
    const PmoveTuning t = pmove3_default_tuning();
    const Walker3World w = wk_world(&t, true);
    CHECK(wk_nav.built);
    walkers3_init(&ws, NULL);
    (void)walkers3_spawn(&ws, 0, vec3(-4, 0, -4), 0.0f, 7, &t);
    const Vec3 target = vec3(-4, 0, 4);   /* straight ahead, behind the wall */
    walkers3_tick(&ws, &w, target, true, WK_TICK);
    CHECK(wk_events(&ws, WALKER3_EV_SPOTTED) == 1 && ws.items[0].state == WALKER3_CHASE);
    int swings = 0, hits = 0;
    const int reached = wk_chase(&ws, &w, target, &swings, &hits);
    CHECK(reached > 0 && swings >= 1 && hits >= 1);
    CHECK(ws.items[0].walk > 0.0f);   /* its legs moved */
    /* Same seeds, same world: the same game. */
    static Walkers3 again;
    walkers3_init(&again, NULL);
    (void)walkers3_spawn(&again, 0, vec3(-4, 0, -4), 0.0f, 7, &t);
    walkers3_tick(&again, &w, target, true, WK_TICK);
    int s2 = 0, h2 = 0;
    CHECK(wk_chase(&again, &w, target, &s2, &h2) == reached && s2 == swings && h2 == hits);
    CHECK(SDL_memcmp(&again.items[0].body.pos, &ws.items[0].body.pos, sizeof(Vec3)) == 0);
}

static void test_hurt_and_die(void)
{
    static Walkers3 ws;
    const PmoveTuning t = pmove3_default_tuning();
    const Walker3World w = wk_world(&t, false);
    Walker3Config c = walker3_config_default();
    c.pain_chance = 1.0f;
    walkers3_init(&ws, &c);
    (void)walkers3_spawn(&ws, 2, vec3(5, 0, -5), 0.0f, 1, &t);
    CHECK(!walkers3_hurt(&ws, 0, 10, vec3(1, 0, 0)) && ws.items[0].state == WALKER3_HURT && wk_events(&ws, WALKER3_EV_HURT) == 1);
    CHECK(ws.items[0].body.vel.x > 0.0f);
    walkers3_tick(&ws, &w, vec3(5, 0, 5), true, WK_TICK);
    CHECK(walkers3_hurt(&ws, 0, 100, vec3(1, 0, 0)) && ws.items[0].state == WALKER3_DEAD);
    CHECK(wk_events(&ws, WALKER3_EV_DIED) == 1 && !walkers3_hurt(&ws, 0, 5, vec3(1, 0, 0)) && walkers3_alive_count(&ws) == 0);
    Vec3 lo, hi;
    walkers3_box(&ws, &w, 0, &lo, &hi);
    CHECK(hi.y - lo.y > 1.7f);
}

/* A hit between ticks: its event is still in the list after the next tick
 * (read there once), and gone after the one after; the tick's own events
 * come after it. A box asked for a walker out of range is empty, at 0. */
static void test_events_between_ticks(void)
{
    static Walkers3 ws;
    const PmoveTuning t = pmove3_default_tuning();
    const Walker3World w = wk_world(&t, false);
    walkers3_init(&ws, NULL);
    (void)walkers3_spawn(&ws, 0, vec3(5, 0, -5), 0.0f, 1, &t);
    (void)walkers3_spawn(&ws, 0, vec3(-5, 0, -5), 0.0f, 2, &t);
    walkers3_tick(&ws, &w, vec3(0, 0, 0), false, WK_TICK);
    CHECK(!walkers3_hurt(&ws, 0, 10, vec3(1, 0, 0)));
    CHECK(walkers3_hurt(&ws, 1, 1000, vec3(1, 0, 0)));
    walkers3_tick(&ws, &w, vec3(5, 0, -3), true, WK_TICK);   /* walker 0 sees the target: SPOTTED */
    CHECK(wk_events(&ws, WALKER3_EV_HURT) == 1 && wk_events(&ws, WALKER3_EV_DIED) == 1);
    CHECK(ws.events[0].kind == WALKER3_EV_HURT && ws.events[0].walker == 0 && ws.events[0].damage == 10);
    CHECK(ws.events[1].kind == WALKER3_EV_DIED && ws.events[1].walker == 1);
    walkers3_tick(&ws, &w, vec3(5, 0, -3), true, WK_TICK);
    CHECK(wk_events(&ws, WALKER3_EV_HURT) == 0 && wk_events(&ws, WALKER3_EV_DIED) == 0);
    Vec3 lo = vec3(9, 9, 9), hi = vec3(9, 9, 9);
    walkers3_box(&ws, &w, WALKERS3_MAX, &lo, &hi);
    CHECK(lo.x == 0.0f && lo.y == 0.0f && lo.z == 0.0f && hi.x == 0.0f && hi.y == 0.0f && hi.z == 0.0f);
    walkers3_box(&ws, &w, -1, &lo, &hi);
    CHECK(hi.y == 0.0f);
}

static void test_separate(void)
{
    static Walkers3 ws;
    const PmoveTuning t = pmove3_default_tuning();
    const Walker3World w = wk_world(&t, false);
    walkers3_init(&ws, NULL);
    (void)walkers3_spawn(&ws, 0, vec3(5, 0, -5), 0.0f, 1, &t);
    (void)walkers3_spawn(&ws, 0, vec3(5.2f, 0, -5), 0.0f, 2, &t);
    walkers3_separate(&ws, &w, NULL);
    CHECK(ws.items[1].body.pos.x - ws.items[0].body.pos.x >= 2.0f * t.half_width - 0.01f);
    for (int i = 2; i < WALKERS3_MAX; i++) (void)walkers3_spawn(&ws, 0, vec3(0, 0, -10), 0.0f, 3, &t);
    CHECK(walkers3_spawn(&ws, 0, vec3(0, 0, -10), 0.0f, 3, &t) == -1 && ws.dropped == 1);
}

int main(void)
{
    printf("test_walker3d\n");
    wk_build();
    test_idle_and_wander();
    test_chase_round_the_wall();
    test_hurt_and_die();
    test_events_between_ticks();
    test_separate();
    return test_finish();
}
