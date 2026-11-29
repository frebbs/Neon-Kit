/* =============================================================================
 * tests/test_props3d.c: the props and rigs (render3d/props3d.h), with no window
 *
 * Every builder draws into a COLLECTING Depth3 (depth3_begin_collect: the
 * vertices land in an array here), so the tests can count and measure what
 * a frame would draw: each thing draws something and drops nothing; the
 * same seed draws the same vertices, another seed others; a low view draws
 * fewer; the wind moves a tree but never a rock; the hazard barrel wears
 * the stripes; a lamp gives its light; a door's frame lies across its slab;
 * a standing humanoid fits a person's box and a dead one lies low.
 *
 * Names carry a pt_ prefix: this test is built with every game, and
 * test_common.h brings in that game's own headers.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "render3d/props3d.h"

enum { PT_CAPACITY = 60000 };
static Depth3Vertex pt_buffer[PT_CAPACITY];   /* static: 2.9 MB, never on the stack */
static Depth3Vertex pt_copy[PT_CAPACITY];
static Depth3 pt_d;

static void pt_begin(void)
{
    depth3_begin_collect(&pt_d, pt_buffer, PT_CAPACITY);
    (void)depth3_begin(&pt_d, NULL);
}

/* The box round every vertex drawn. */
static void pt_bounds(Vec3 *lo, Vec3 *hi)
{
    *lo = vec3(1e9f, 1e9f, 1e9f);
    *hi = vec3(-1e9f, -1e9f, -1e9f);
    for (Uint32 i = 0; i < pt_d.count; i++) {
        const Depth3Vertex *v = &pt_buffer[i];
        *lo = vec3(SDL_min(lo->x, v->x), SDL_min(lo->y, v->y), SDL_min(lo->z, v->z));
        *hi = vec3(SDL_max(hi->x, v->x), SDL_max(hi->y, v->y), SDL_max(hi->z, v->z));
    }
}

static Uint32 pt_tree(const Props3View *v, Props3TreeKind kind, Uint32 seed)
{
    pt_begin();
    const Props3Tree t = props3_tree_default(kind);
    props3_tree(&pt_d, v, vec3(0, 0, 0), &t, seed);
    return pt_d.count;
}

static void test_trees(void)
{
    Props3View v = props3_view_default();
    for (int k = 0; k < PROPS3_TREE_KINDS; k++) {
        const Uint32 full = pt_tree(&v, (Props3TreeKind)k, 7);
        CHECK(full > 0 && full % 3 == 0 && pt_d.dropped == 0);
        const Props3Tree t = props3_tree_default((Props3TreeKind)k);
        Vec3 lo, hi;
        pt_bounds(&lo, &hi);
        CHECK(lo.y > -0.5f && hi.y < t.height * 1.3f && hi.y > t.height * 0.5f);   /* stands on its foot, about its height */
        SDL_memcpy(pt_copy, pt_buffer, full * sizeof pt_buffer[0]);
        CHECK(pt_tree(&v, (Props3TreeKind)k, 7) == full && SDL_memcmp(pt_copy, pt_buffer, full * sizeof pt_buffer[0]) == 0);
        const Uint32 other = pt_tree(&v, (Props3TreeKind)k, 8);
        CHECK(other != full || SDL_memcmp(pt_copy, pt_buffer, full * sizeof pt_buffer[0]) != 0);
        v.low = true;
        CHECK(pt_tree(&v, (Props3TreeKind)k, 7) < full);
        v.low = false;
        CHECK(props3_tree_trunk_radius(&t) > 0.0f);
    }
    /* The wind moves a tree as time goes on. */
    const Uint32 n = pt_tree(&v, PROPS3_TREE_BROADLEAF, 3);
    SDL_memcpy(pt_copy, pt_buffer, n * sizeof pt_buffer[0]);
    v.time = 1.7f;
    CHECK(pt_tree(&v, PROPS3_TREE_BROADLEAF, 3) == n && SDL_memcmp(pt_copy, pt_buffer, n * sizeof pt_buffer[0]) != 0);
}

static void test_small_plants_and_rocks(void)
{
    Props3View v = props3_view_default();
    const Props3Bush bush = props3_bush_default();
    const Props3Grass grass = props3_grass_default();
    const Props3Mushroom mush = props3_mushroom_default();
    const Props3Rock rock = props3_rock_default();
    pt_begin();
    props3_bush(&pt_d, &v, vec3(0, 0, 0), &bush, 1);
    CHECK(pt_d.count > 0);
    pt_begin();
    props3_grass(&pt_d, &v, vec3(0, 0, 0), &grass, 1);
    CHECK(pt_d.count > 0);
    pt_begin();
    props3_mushroom(&pt_d, &v, vec3(0, 0, 0), &mush, 1);
    CHECK(pt_d.count > 0);
    /* A rock never sways: the same at any time. */
    pt_begin();
    props3_rock(&pt_d, &v, vec3(2, 0, 3), &rock, 5);
    const Uint32 n = pt_d.count;
    CHECK(n > 0);
    Vec3 lo, hi;
    pt_bounds(&lo, &hi);
    CHECK(lo.y >= -0.01f && hi.y <= rock.size * rock.height_share * 1.3f);
    SDL_memcpy(pt_copy, pt_buffer, n * sizeof pt_buffer[0]);
    v.time = 4.0f;
    pt_begin();
    props3_rock(&pt_d, &v, vec3(2, 0, 3), &rock, 5);
    CHECK(pt_d.count == n && SDL_memcmp(pt_copy, pt_buffer, n * sizeof pt_buffer[0]) == 0);
}

/* True if some vertex drawn wears 'pattern' (the material code's low bits, no detail). */
static bool pt_has_pattern(Depth3Pattern pattern)
{
    for (Uint32 i = 0; i < pt_d.count; i++) {
        if ((int)pt_buffer[i].pattern % DEPTH3_CODE_DETAIL == (int)pattern) return true;
    }
    return false;
}

static void test_built_things(void)
{
    const Frame3 f = frame3_yaw(vec3(0, 0, 0), 0.0f);
    const Props3Crate crate = props3_crate_default();
    pt_begin();
    props3_crate(&pt_d, &f, &crate);
    Vec3 lo, hi;
    pt_bounds(&lo, &hi);
    CHECK(pt_d.count > 0 && lo.y >= -0.02f && hi.y <= crate.half.y * 2.0f + 0.05f);
    const Props3Barrel plain = props3_barrel_default(false), hazard = props3_barrel_default(true);
    pt_begin();
    props3_barrel(&pt_d, &f, &plain);
    CHECK(pt_d.count > 0 && !pt_has_pattern(DEPTH3_PATTERN_STRIPES));
    pt_begin();
    props3_barrel(&pt_d, &f, &hazard);
    CHECK(pt_has_pattern(DEPTH3_PATTERN_STRIPES));
    const Props3Panel panel = props3_panel_default();
    const Props3Pillar pillar = props3_pillar_default();
    const Props3Arch arch = props3_arch_default();
    pt_begin();
    props3_wall_panel(&pt_d, &f, &panel);
    props3_pillar(&pt_d, &f, &pillar);
    props3_arch(&pt_d, &f, &arch);
    CHECK(pt_d.count > 0 && pt_d.dropped == 0);
    pt_begin();
    props3_arch(&pt_d, &f, &arch);
    pt_bounds(&lo, &hi);
    CHECK(hi.y > arch.height + arch.width * 0.5f && SDL_fabsf(lo.x + hi.x) < 0.01f);   /* the curve over it, even both sides */
    /* Pickups and the keycard. */
    const Props3Health health = props3_health_default();
    const Props3Ammo ammo = props3_ammo_default();
    const Props3Keycard card = props3_keycard_default();
    pt_begin();
    const Frame3 pf = props3_pickup_frame(vec3(1, 0, 1), 0.2f, 0.5f);
    CHECK(SDL_fabsf(pf.o.y - 0.2f) < 1e-5f);
    props3_health(&pt_d, &pf, &health);
    props3_ammo(&pt_d, &pf, &ammo);
    props3_keycard(&pt_d, vec3(0, 0, 0), (Color){ 1, 0, 0, 1 }, 0.3f, &card);
    CHECK(pt_d.count > 0 && pt_d.dropped == 0);
}

static void test_door_and_lamp(void)
{
    Vec3 h;
    /* A slab thin along x: its frame's z (through the slab) is x. */
    const Frame3 f = props3_door_frame(vec3(4.0f, 0.0f, -1.0f), vec3(4.2f, 3.0f, 1.0f), vec3(0, 0.5f, 0), &h);
    CHECK(SDL_fabsf(f.z.x) > 0.99f && SDL_fabsf(h.x - 1.0f) < 1e-5f && SDL_fabsf(h.z - 0.1f) < 1e-5f);
    CHECK(SDL_fabsf(f.o.y - 0.5f) < 1e-5f);
    CHECK(props3_door_strip_glow(false, false, 0.0f) == 1.4f && props3_door_strip_glow(true, true, 0.0f) == 1.8f);
    const Props3Door door = props3_door_default((Color){ 0, 0, 1, 1 }, true);
    pt_begin();
    props3_door(&pt_d, &f, h, &door);
    CHECK(pt_d.count > 0);
    const Props3Lamp lamp = props3_lamp_default();
    pt_begin();
    const Depth3Light light = props3_lamp_post(&pt_d, vec3(0, 0, 0), 0.0f, &lamp);
    CHECK(pt_d.count > 0 && light.radius == lamp.light_radius && light.pos.y > 1.0f && light.pos.y < lamp.height);
}

static void test_rigs(void)
{
    /* Poses: the mix's ends, and a walk's legs swinging against each other. */
    const Props3Pose a = props3_pose_walk(0.7f, 1.0f), b = props3_pose_dead(0.0f, 1.0f);
    const Props3Pose m0 = props3_pose_mix(&a, &b, 0.0f), m1 = props3_pose_mix(&a, &b, 1.0f);
    CHECK(SDL_memcmp(&m0, &a, sizeof a) == 0 && SDL_fabsf(m1.v[PROPS3_FALL] - b.v[PROPS3_FALL]) < 1e-6f);
    /* Past either end: that end, never a pose beyond it. */
    const Props3Pose under = props3_pose_mix(&a, &b, -0.5f), over = props3_pose_mix(&a, &b, 1.7f);
    CHECK(SDL_memcmp(&under, &m0, sizeof a) == 0 && SDL_memcmp(&over, &m1, sizeof a) == 0);
    CHECK(SDL_fabsf(a.v[PROPS3_LEG_L] + a.v[PROPS3_LEG_R]) < 1e-6f && a.v[PROPS3_LEG_L] != 0.0f);
    CHECK(props3_pose_attack(0.0f, 0.3f, 0.4f).v[PROPS3_ARM_L] < -1.5f);   /* the arms up in the wind-up */
    /* Standing, it fits a person's box at its feet; dead, it lies low. */
    const Frame3 root = frame3_yaw(vec3(0, 0, 0), 0.0f);
    const Props3Humanoid human = props3_humanoid_default();
    const Props3Pose stand = props3_pose_walk(0.0f, 0.0f);
    pt_begin();
    props3_humanoid(&pt_d, &root, &human, &stand);
    Vec3 lo, hi;
    pt_bounds(&lo, &hi);
    CHECK(pt_d.count > 100 && lo.y > -0.15f && hi.y > 1.6f && hi.y < 2.0f && hi.x - lo.x < 0.9f);
    pt_begin();
    props3_humanoid(&pt_d, &root, &human, &b);
    pt_bounds(&lo, &hi);
    CHECK(hi.y < 0.8f);
    const Props3Quadruped beast = props3_quadruped_default();
    const Props3QuadPose trot = { .phase = 1.0f, .stride = 1.0f };
    pt_begin();
    props3_quadruped(&pt_d, &root, &beast, &trot);
    pt_bounds(&lo, &hi);
    CHECK(pt_d.count > 100 && lo.y > -0.15f && hi.y < beast.height * 1.8f);
    /* A hurt flash turns it towards red and lights it. */
    const Paint hurt = props3_hurt_paint(0.5f, (Color){ 0.2f, 0.2f, 0.8f, 1 }, 0.0f);
    CHECK(hurt.color.r > 0.4f && hurt.glow > 0.0f);
}

static void test_hash(void)
{
    CHECK(props3_hash01(1, 2) == props3_hash01(1, 2));
    CHECK(props3_hash01(1, 2) != props3_hash01(1, 3));
    float lo = 1.0f, hi = 0.0f;
    for (Uint32 k = 0; k < 1000; k++) {
        lo = SDL_min(lo, props3_hash01(99, k));
        hi = SDL_max(hi, props3_hash01(99, k));
    }
    CHECK(lo >= 0.0f && lo < 0.05f && hi <= 1.0f && hi > 0.95f);
}

int main(void)
{
    printf("test_props3d\n");
    test_hash();
    test_trees();
    test_small_plants_and_rocks();
    test_built_things();
    test_door_and_lamp();
    test_rigs();
    return test_finish();
}
