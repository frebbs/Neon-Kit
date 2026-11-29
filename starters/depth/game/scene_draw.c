/* =============================================================================
 * game/scene_draw.c: the level in the lit 3D pass (see scene.h)
 *
 * The brushes are drawn face by face (brush3_face: each face of a convex
 * solid is a convex polygon) in their material's colour and shader pattern
 * (depth3_polygon). Everything else is the world kit's shapes
 * (render3d/props3d.h): a tree, a bush, a rock, a crate, the door's slab,
 * the keycard, the health boxes, the barrels, and the walkers as a posed
 * humanoid rig from their state in systems/walker3d.h. Colours and shapes
 * are design, so they stay in code.
 * ============================================================================= */
#include "game/scene.h"

#include <SDL3/SDL.h>
#include "core/config.h"   /* GAME_TICK_DT */
#include "core/tuning.h"
#include "render3d/props3d.h"

typedef struct MaterialLook {
    Color         color;
    Depth3Pattern pattern;   /* drawn in the shader: no texture needed */
} MaterialLook;

/* YOUR GAME: its materials' colours and patterns. */
static const MaterialLook MATERIALS[MAT_COUNT] = {
    [MAT_FLOOR] = { { 0.30f, 0.31f, 0.34f, 1 }, DEPTH3_PATTERN_GRATING },
    [MAT_WALL] = { { 0.42f, 0.44f, 0.48f, 1 }, DEPTH3_PATTERN_PANELS },
    [MAT_CEILING] = { { 0.20f, 0.21f, 0.24f, 1 }, DEPTH3_PATTERN_PLAIN },
    [MAT_GROUND] = { { 0.52f, 0.46f, 0.34f, 1 }, DEPTH3_PATTERN_SAND },
    [MAT_STONE] = { { 0.50f, 0.47f, 0.43f, 1 }, DEPTH3_PATTERN_ROCK },
    [MAT_TRIM] = { { 0.36f, 0.38f, 0.42f, 1 }, DEPTH3_PATTERN_HULL },
};

static void draw_brushes(Depth3 *d, const Level *l)
{
    for (int i = 0; i < l->brush_count; i++) {
        const Brush3 *b = &l->brushes[i];
        if (b->material < 0 || b->material >= MAT_COUNT || b->material == MAT_CLIP) continue;
        const MaterialLook *m = &MATERIALS[b->material];
        for (int p = 0; p < b->plane_count; p++) {
            Vec3 pts[BRUSH3_MAX_FACE_POINTS];   /* the face's corners: an array on the stack, filled by brush3_face */
            const int n = brush3_face(b, p, pts);
            if (n >= 3) depth3_polygon(d, pts, n, b->planes[p].normal, m->color, 0.0f, m->pattern);
        }
    }
}

void scene_draw_sky(Depth3 *d, Vec3 eye)
{
    const float s = 1500.0f;   /* far beyond the level: the sky pattern ignores light and fog */
    for (int axis = 0; axis < 3; axis++) {
        for (int k = -1; k <= 1; k += 2) {
            Vec3 pts[4];
            for (int c = 0; c < 4; c++) {
                const float u = (c == 1 || c == 2) ? s : -s, v = c >= 2 ? s : -s, w = (float)k * s;
                pts[c] = vec3_add(eye, axis == 0 ? vec3(w, u, v) : axis == 1 ? vec3(u, w, v) : vec3(u, v, w));
            }
            const Vec3 n = axis == 0 ? vec3((float)-k, 0, 0) : axis == 1 ? vec3(0, (float)-k, 0) : vec3(0, 0, (float)-k);
            depth3_polygon(d, pts, 4, n, (Color){ 0, 0, 0, 1 }, 0.0f, DEPTH3_PATTERN_SKY);
        }
    }
}

/* One thing that stands still: a plant or a rock at its foot, a crate on a Frame3. */
static void draw_thing(Depth3 *d, const LevelThing *t, const Props3View *v)
{
    if (t->type == THING_TREE) {
        Props3Tree tree = props3_tree_default((Props3TreeKind)t->kind);
        tree.height = t->size;
        props3_tree(d, v, t->pos, &tree, t->seed);   /* the same seed: the same tree every frame */
    } else if (t->type == THING_BUSH) {
        const Props3Bush b = props3_bush_default();
        props3_bush(d, v, t->pos, &b, t->seed);
    } else if (t->type == THING_ROCK) {
        Props3Rock r = props3_rock_default();
        r.size = t->size;
        props3_rock(d, v, t->pos, &r, t->seed);
    } else if (t->type == THING_CRATE) {
        Props3Crate c = props3_crate_default();
        c.half = vec3(t->size * 0.5f, t->size * 0.5f, t->size * 0.5f);
        const Frame3 f = frame3_yaw(t->pos, t->yaw);
        props3_crate(d, &f, &c);
    }
}

/* The exit pad: a glowing plate between two posts. */
static void draw_exit(Depth3 *d, const Level *l, float time)
{
    const Vec3 lo = l->exit_lo, hi = l->exit_hi;
    const Frame3 f = frame3_yaw(vec3((lo.x + hi.x) * 0.5f, 0.02f, (lo.z + hi.z) * 0.5f), 0.0f);
    const Paint glow = { { 0.2f, 1.0f, 0.5f, 1 }, 0.8f + 0.4f * SDL_sinf(time * 3.0f) };
    shape_box_in(d, &f, vec3(0, 0, 0), vec3((hi.x - lo.x) * 0.5f, 0.02f, (hi.z - lo.z) * 0.5f), glow);
    for (int s = -1; s <= 1; s += 2) shape_box_in(d, &f, vec3((float)s * (hi.x - lo.x) * 0.5f, 1.2f, 0), vec3(0.06f, 1.2f, 0.06f), glow);
}

static void draw_doors(Depth3 *d, const World *w, float alpha, float time)
{
    for (int k = 0; k < w->doors.count; k++) {
        const Door3 *door = &w->doors.doors[k];
        const Vec3 offset = mover3_slide_offset(door->slide, doors3_open_between(&w->doors, k, alpha));
        Vec3 half;
        const Frame3 f = props3_door_frame(door->mover.shape.mins, door->mover.shape.maxs, offset, &half);
        Props3Door p = props3_door_default(level_key_color(door->key), door->key != 0);
        p.strip_glow = props3_door_strip_glow(door->key != 0, keys3_has(w->player.keys, door->key), time);
        props3_door(d, &f, half, &p);
    }
}

static void draw_pickups(Depth3 *d, const World *w, float time)
{
    const Props3Health health = props3_health_default();
    const Props3Keycard card = props3_keycard_default();
    for (int i = 0; i < w->pickups.count; i++) {
        if (!pickups3_present(&w->pickups, i)) continue;
        const Pickup3 *p = &w->pickups.items[i];
        if (p->kind == PICKUP_KEY) {
            props3_keycard(d, p->pos, level_key_color(p->amount), time, &card);
        } else {
            const Frame3 f = props3_pickup_frame(p->pos, pickups3_bob(&w->pickups, i, time), pickups3_spin(&w->pickups, i, time));
            props3_health(d, &f, &health);
        }
    }
}

static void draw_barrels(Depth3 *d, const World *w)
{
    for (int i = 0; i < w->hazards.count; i++) {
        const Barrel3 *b = &w->hazards.barrels[i];
        if (!b->active) continue;
        Props3Barrel look = props3_barrel_default(b->kind == 1);
        look.hurt = b->lit ? 0.5f + 0.5f * SDL_sinf(w->time * 40.0f) : b->hurt_flash;   /* a lit fuse flickers */
        const Frame3 f = frame3_yaw(b->pos, (float)i * 0.7f);
        props3_barrel(d, &f, &look);
    }
}

/* A walker as a humanoid rig, posed from its state (props3_pose_*). YOUR GAME: its own monsters' looks. */
static void draw_walker(Depth3 *d, const World *w, const Walker3 *m, float alpha)
{
    const Walker3Config *c = &w->walkers.kinds[SDL_clamp(m->kind, 0, WALKERS3_KINDS - 1)];
    const Vec3 pos = vec3_lerp(m->body.prev_pos, m->body.pos, alpha);
    const float yaw = m->body.prev_yaw + angle_delta(m->body.prev_yaw, m->body.yaw) * alpha;
    const float phase = m->prev_walk + (m->walk - m->prev_walk) * alpha;
    const float stride = SDL_clamp(pmove3_ground_speed(&m->body) / SDL_max(c->speed, 0.1f), 0.0f, 1.0f);
    const float t = m->state_time + alpha * GAME_TICK_DT, attack = SDL_max(c->windup + c->recover, 0.01f);
    Props3Humanoid h = props3_humanoid_default();   /* a shambler: grey-green, stooped, its arms out ahead */
    h.skin = (Paint){ { 0.46f, 0.56f, 0.44f, 1 }, 0 };
    h.shirt = (Paint){ { 0.22f, 0.20f, 0.24f, 1 }, 0 };
    h.eyes = (Paint){ { 1.0f, 0.85f, 0.35f, 1 }, 2.5f };
    h.hunch = 0.35f;
    h.reach = m->state == WALKER3_DEAD ? 0.0f : -1.2f;
    h.hurt = m->hurt_flash;
    Props3Pose p;
    switch (m->state) {
    case WALKER3_ATTACK: p = props3_pose_attack(phase, t / attack, c->windup / attack); break;
    case WALKER3_HURT:   p = props3_pose_hurt(phase, t / SDL_max(c->hurt_time, 0.01f)); break;
    case WALKER3_DEAD:   p = props3_pose_dead(phase, t); break;
    case WALKER3_IDLE:   p = props3_pose_walk(w->time * 2.0f, 0.0f); break;   /* stride 0: an idle sway */
    case WALKER3_WANDER:
    case WALKER3_CHASE:
    default:             p = props3_pose_walk(phase, stride); break;
    }
    const Frame3 root = frame3_yaw(pos, yaw);   /* at its feet, facing its way */
    props3_humanoid(d, &root, &h, &p);
}

/* The blasts' fireballs (soft veils facing the eye) and the last shot's tracer. */
static void draw_flashes(Depth3 *d, const World *w, Vec3 eye, float yaw, float pitch)
{
    Vec3 right, up;
    depth3_camera_axes(yaw, pitch, NULL, &right, &up);
    for (int i = 0; i < FLASH_MAX; i++) {
        const BlastFlash *f = &w->flashes[i];
        if (!f->active) continue;
        const float k = SDL_clamp(f->age / SDL_max(tune.blast_light_time, 0.01f), 0.0f, 1.0f);
        shape_veil(d, f->pos, eye, right, up, f->radius * (0.3f + 0.4f * k), 10, (float)i, 0.2f + 0.8f * k,
                   (Paint){ { 1.0f, 0.55f, 0.15f, 1 }, 4.0f * (1.0f - k) });
    }
    if (w->shot_age < tune.tracer_time) shape_streak(d, w->shot_from, w->shot_to, 0.01f, 0.03f, eye, (Paint){ { 0.6f, 0.95f, 1.0f, 1 }, 3.0f });
}

void scene_draw_world(Depth3 *d, const World *w, Vec3 eye, float alpha)
{
    const float time = w->time + alpha * GAME_TICK_DT;
    draw_brushes(d, &w->level);
    Props3View view = props3_view_default();   /* the wind and the clock the plants sway by */
    view.time = time;
    view.wind = vec3(tune.wind_sway, 0.0f, tune.wind_sway);
    for (int i = 0; i < w->level.thing_count; i++) draw_thing(d, &w->level.things[i], &view);
    draw_exit(d, &w->level, time);
    draw_doors(d, w, alpha, time);
    draw_pickups(d, w, time);
    draw_barrels(d, w);
    for (int i = 0; i < WALKERS3_MAX; i++) {
        if (w->walkers.items[i].active) draw_walker(d, w, &w->walkers.items[i], alpha);
    }
    draw_flashes(d, w, eye, world_yaw(w, alpha), world_pitch(w, alpha));
}

void scene_draw_gun(Depth3 *d, const World *w, Vec3 eye, float yaw, float pitch)
{
    if (!w->player.alive) return;
    Vec3 fwd, right, up;
    depth3_camera_axes(yaw, pitch, &fwd, &right, &up);
    const float kick = w->shot_age < 0.1f ? (0.1f - w->shot_age) * 0.6f : 0.0f;   /* back a little after a shot */
    const Vec3 at = vec3_add(eye, vec3_add(vec3_scale(right, 0.16f), vec3_add(vec3_scale(up, -0.15f), vec3_scale(fwd, 0.42f - kick))));
    const Frame3 f = frame3_axes(at, right, up, fwd);   /* a frame that turns with the view */
    shape_box_in(d, &f, vec3(0, 0, 0), vec3(0.018f, 0.024f, 0.13f), (Paint){ { 0.16f, 0.17f, 0.19f, 1 }, 0.05f });
    shape_box_in(d, &f, vec3(0, -0.04f, -0.06f), vec3(0.012f, 0.035f, 0.016f), (Paint){ { 0.12f, 0.12f, 0.13f, 1 }, 0 });
    shape_box_in(d, &f, vec3(0, 0.026f, 0.01f), vec3(0.006f, 0.004f, 0.1f), (Paint){ { 0.3f, 0.9f, 1.0f, 1 }, 0.9f });
}
