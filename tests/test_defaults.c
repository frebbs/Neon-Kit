/* =============================================================================
 * tests/test_defaults.c: the engine's *_default() params, with no window
 *
 * The engine's usual pattern is a params struct with an engine default from
 * a *_default() function, the caller changing a field or two. Each default
 * here is checked for being SANE: its values are in range, and the call it
 * is made for runs with it as it is (a land is generated, a body lands on
 * it, a style draws something into a renderer that only collects vertices,
 * a shot finds its target). The rack's rack_set_slot, the plural alias
 * backdrop_lights_defaults and the quadruped's pose makers are here too.
 *
 * Names carry a df_ prefix: this test is built with every game, and
 * test_common.h brings in that game's own headers.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "physics/aim3d.h"
#include "physics/ground.h"
#include "physics/heightmap.h"
#include "physics/landgen.h"
#include "physics/mapgen.h"
#include "physics/scatter.h"
#include "physics/shots2d.h"
#include "render/backdrop_lights.h"
#include "render/parallax.h"
#include "render/renderer.h"
#include "render3d/chase3d.h"
#include "render3d/depth3d.h"
#include "render3d/landdraw.h"
#include "render3d/mesh3d.h"
#include "render3d/mesh3d_oriented.h"
#include "render3d/orient3d.h"
#include "render3d/props3d.h"
#include "render3d/view3d.h"
#include "systems/rack.h"
#include "ui/hud.h"
#include "ui/inventory.h"
#include "ui/radar.h"
#include "ui/reticle.h"

/* Big things live in static memory, never on the stack. */
static Renderer     df_r;
static Vertex       df_buffer[RENDERER_MAX_VERTICES];
static Ground       df_ground;
static Tilemap      df_map;
static HeightMap    df_land;
static ScatterSpot  df_spots[4096];
enum { DF_DEPTH_CAPACITY = 60000 };
static Depth3Vertex df_depth_buffer[DF_DEPTH_CAPACITY];
static Depth3       df_d;

/* Starts collecting afresh; returns the renderer. */
static Renderer *df_collect(void)
{
    renderer_begin_collect(&df_r, df_buffer, RENDERER_MAX_VERTICES);
    return &df_r;
}

static Uint32 df_collected(void)
{
    Uint32 n = 0;
    renderer_collected(&df_r, &n);
    return n;
}

static bool df_color_ok(Color c)
{
    return c.r >= 0.0f && c.g >= 0.0f && c.b >= 0.0f && c.a > 0.0f && c.a <= 1.0f;
}

/* ---- 2D -------------------------------------------------------------------- */

static void test_land_and_body(void)
{
    const LandRules rules = land_rules_default();
    CHECK(rules.base_y > 0.0f && rules.base_y < 1080.0f && rules.hill_height > 0.0f && rules.gap_width > 0.0f);
    CHECK(rules.bridge_chance >= 0.0f && rules.bridge_chance <= 1.0f);
    ground_init(&df_ground, 20.0f, 0.0f, rules.base_y, 30.0f);
    land_fill(&df_ground, &rules, 0);
    /* Every kind of chunk comes up in the first hundred. */
    bool seen[LAND_BRIDGED_POOL + 1] = { false };
    for (long c = 1; c <= 100; c++) seen[land_chunk_feature(&rules, c)] = true;
    CHECK(seen[LAND_FLAT] && seen[LAND_HILL] && seen[LAND_PLATEAU] && (seen[LAND_POOL] || seen[LAND_BRIDGED_POOL]));

    /* A body dropped over the start lands on the ground there and stays inside its stretch. */
    const BodyMove move = body_move_default();
    CHECK(move.gravity > 0.0f && move.max_fall > 0.0f && move.feet > 0.0f && move.min_x < move.max_x);
    Body b = { .pos = vec2(100.0f, rules.base_y - 300.0f) };
    b.prev_pos = b.pos;
    for (int t = 0; t < 240; t++) body_step(&b, &df_ground, &move, GAME_TICK_DT);
    CHECK(b.on_ground && SDL_fabsf(b.pos.y + move.feet - ground_y_at(&df_ground, b.pos.x)) < 1.0f);
    b.vel.x = -500.0f;
    for (int t = 0; t < 60; t++) body_step(&b, &df_ground, &move, GAME_TICK_DT);
    CHECK(b.pos.x >= move.min_x);

    /* The ground's look draws the land. */
    const GroundStyle style = ground_style_default();
    CHECK(df_color_ok(style.land_line) && df_color_ok(style.water_fill) && style.line_width > 0.0f && style.bottom >= 1080.0f);
    ground_draw_styled(&df_ground, df_collect(), &style);
    CHECK(df_collected() > 0);
}

static void test_map(void)
{
    const MapRules rules = map_rules_default();
    CHECK(rules.cols <= TILEMAP_COLS_MAX && rules.rows <= TILEMAP_ROWS_MAX && rules.rooms <= MAP_ROOMS_MAX);
    CHECK(rules.room_min >= 2 && rules.room_min <= rules.room_max && rules.corridor >= 1 && rules.corridor <= 3);
    MapRoom rooms[MAP_ROOMS_MAX];
    const int count = map_generate(&df_map, &rules, 60.0f, vec2(0.0f, 0.0f), rooms);
    CHECK(count >= 3 && count <= rules.rooms);
    for (int i = 0; i < count; i++) {
        CHECK(rooms[i].col >= 1 && rooms[i].row >= 1 && rooms[i].col + rooms[i].cols < rules.cols && rooms[i].row + rooms[i].rows < rules.rows);
    }
}

static void test_2d_looks(void)
{
    /* Shots: a streak, and a hot shot with its core inside its body. */
    const Shot2DLook look = shot2d_look_default();
    CHECK(look.scale == 1.0f && look.width > 0.0f && look.length > 0.0f);
    CHECK(look.core_width < look.width && look.core_length < look.length && df_color_ok(look.color) && df_color_ok(look.core));
    const Shot2D s = { .pos = vec2(500.0f, 500.0f), .prev_pos = vec2(500.0f, 510.0f), .vel = vec2(0.0f, -600.0f), .alive = true };
    shot2d_draw_streak(df_collect(), &s, 1.0f, &look);
    const Uint32 streak = df_collected();
    shot2d_draw_hot(df_collect(), &s, 1.0f, &look);
    CHECK(streak > 0 && df_collected() == streak * 2);

    /* A ridge: crests inside its height, drawn across the screen. */
    const ParallaxRidge ridge = parallax_ridge_default();
    CHECK(ridge.factor > 0.0f && ridge.factor < 1.0f && ridge.base_y - ridge.height > 0.0f && ridge.bottom >= ridge.base_y);
    for (int k = 0; k < 50; k++) {
        const float h = parallax_ridge_at(&ridge, (float)k * 37.0f);
        CHECK(h >= 0.0f && h <= 1.0f);
    }
    parallax_ridge_draw(df_collect(), &ridge, 1234.0f);
    CHECK(df_collected() > 0);

    /* The inventory bar: its slots on the screen, each found under its own middle. */
    const InventoryBar bar = inventory_bar_default();
    CHECK(bar.slots > 0 && bar.slots <= INVENTORY_MAX && bar.slot > 0.0f && bar.gap >= 0.0f);
    for (int i = 0; i < bar.slots; i++) {
        const Vec2 c = inventory_slot_center(&bar, i);
        CHECK(c.x > 0.0f && c.x < 1920.0f && c.y > 0.0f && c.y < 1080.0f && inventory_slot_at(&bar, c) == i);
    }
    Inventory inv;
    inventory_clear(&inv);
    inventory_draw_slots(&inv, &bar, df_collect(), (Color){ 0.3f, 0.9f, 1.0f, 1.0f }, 2.0f);
    CHECK(df_collected() > 0);

    /* A bar: the fill and its frame. */
    const HudBarStyle bs = hud_bar_style_default();
    CHECK(df_color_ok(bs.fill) && bs.fill_alpha > 0.0f && bs.fill_alpha <= 1.0f && bs.frame_width > 0.0f && bs.low_share == 0.0f);
    hud_bar(df_collect(), vec2(100.0f, 100.0f), 260.0f, 14.0f, 0.5f, 0.0f, &bs);
    CHECK(df_collected() > 0);

    /* The backdrop's old plural name gives exactly the same style. */
    const BackdropLights a = backdrop_lights_default(), b = backdrop_lights_defaults();
    CHECK(SDL_memcmp(&a, &b, sizeof a) == 0 && a.motes > 0);
}

static void test_rack_slots(void)
{
    Rack r;
    rack_init(&r, 3, 2, 0);
    rack_set_slot(&r, 0, 0, true);    /* the standard gun: never runs out */
    rack_set_slot(&r, 1, 20, false);
    rack_set_slot(&r, 2, -5, false);  /* a negative capacity holds nothing */
    rack_set_slot(&r, 3, 99, true);   /* outside the rack: ignored */
    rack_set_slot(&r, -1, 99, true);
    CHECK(r.unlimited[0] && !r.unlimited[1] && r.capacity[1] == 20 && r.capacity[2] == 0);
    CHECK(r.capacity[3] == 0 && !r.unlimited[3]);
    CHECK(rack_ready(&r, 0) && !rack_ready(&r, 1));
    CHECK(rack_add(&r, 1, 50) == 20 && r.ammo[1] == 20 && rack_ready(&r, 1));
    CHECK(rack_add(&r, 2, 5) == 0);
}

/* ---- 3D -------------------------------------------------------------------- */

static void test_land_3d(void)
{
    const HeightMapShape shape = heightmap_shape_default();
    CHECK(shape.size == HEIGHTMAP_MAX && shape.tile > 0.0f && shape.octaves > 0 && shape.sea_share >= 0.0f && shape.sea_share < 1.0f);
    CHECK(shape.outposts < HEIGHTMAP_PADS_MAX);
    heightmap_generate(&df_land, 7u, &shape);
    CHECK(df_land.size == shape.size && df_land.pad_count >= 1 && df_land.sea_level > 0.0f);

    const ScatterRules rules = scatter_rules_default();
    CHECK(rules.salt_density >= shape.octaves && rules.salt_chance != HEIGHTMAP_SALT_OUTPOST && rules.avoid == NULL);
    CHECK(rules.density > 0.0f && rules.density <= 1.0f && rules.jitter >= 0.0f && rules.jitter < 1.0f);
    const int count = scatter_plant(df_spots, (int)(sizeof df_spots / sizeof df_spots[0]), &df_land, 7u, &rules);
    CHECK(count > 100);
    for (int n = 0; n < count; n++) CHECK(!heightmap_tile_is_sea(&df_land, df_spots[n].i, df_spots[n].j));

    /* A tile in the default look: two triangles and four outlines. */
    const LandTileLook look = landdraw_tile_look_default();
    CHECK(look.texture == NULL && look.outline && look.line_width > 0.0f && df_color_ok(look.fill) && df_color_ok(look.tint));
    const LandTile t = { .a = { 100, 100 }, .b = { 200, 100 }, .c = { 100, 200 }, .d = { 200, 200 }, .depth = 10.0f };
    landdraw_tile_look(df_collect(), &t, &look);
    CHECK(df_collected() > 6);
}

static void test_aim_and_chase(void)
{
    const Aim3Shot shot = aim3_shot_default();
    CHECK(shot.speed > 0.0f && shot.gravity >= 0.0f && shot.life > 0.0f);
    Vec3 dir = vec3(0.0f, 0.0f, 0.0f);
    CHECK(aim3_solution(vec3(0, 0, 0), vec3(0, 0, 0), vec3(0, 0, 500), vec3(50, 0, 0), shot, &dir));
    CHECK(SDL_fabsf(vec3_length(dir) - 1.0f) < 0.001f && dir.z > 0.9f && dir.x > 0.0f);   /* ahead, led to the right */

    /* The chase eye: above and behind a craft facing north. */
    const Chase3Offset off = chase3_offset_default();
    const Vec3 eye = chase3_eye(quat_identity(), vec3(0, 0, 0), off);
    CHECK(off.up > 0.0f && off.forward < 0.0f && eye.y > 0.0f && eye.z < 0.0f && SDL_fabsf(eye.x) < 0.001f);
}

static void test_meshes(void)
{
    static const Vec3 POINTS[] = { { -1, 0, 0 }, { 1, 0, 0 }, { 0, 2, 0 } };
    static const Mesh3Face FACES[] = { { 0, 1, 2, 0, 1, MESH3_EDGES_ALL } };
    static const Color PALETTE[] = { { 0.1f, 0.2f, 0.3f, 1 }, { 0.3f, 0.9f, 1.0f, 1 } };
    const Mesh3 mesh = { POINTS, 3, NULL, 0, FACES, 1 };
    View3 v;
    view3_init(&v, vec3(0.0f, 1.0f, -10.0f), 0.0f, 0.0f, SDL_PI_F * 0.5f, vec2(1920.0f, 1080.0f), vec2(960.0f, 540.0f), 1.0f);

    Mesh3Style style = mesh3_style_default();
    CHECK(style.palette == NULL && style.line_width > 0.0f && style.brightness > 0.0f);
    REQUIRE(style.light != NULL);   /* read on the next line */
    CHECK(SDL_fabsf(vec3_length(*style.light) - 1.0f) < 0.001f && style.ambient > 0.0f && style.ambient < 1.0f);
    /* No palette yet: nothing drawn (and nothing read through NULL). */
    mesh3_draw(df_collect(), &v, &mesh, vec3(0, 0, 0), 1.0f, 0.0f, &style);
    CHECK(df_collected() == 0);
    style.palette = PALETTE;
    mesh3_draw(df_collect(), &v, &mesh, vec3(0, 0, 0), 1.0f, 0.0f, &style);
    const Uint32 drawn = df_collected();
    CHECK(drawn == 3 + 18);   /* the fill and three outlines */

    /* The oriented default with a yaw-only basis draws what mesh3_draw draws. */
    Mesh3OrientedStyle os = mesh3_oriented_style_default();
    CHECK(os.base.palette == NULL && !os.cull_back && !os.light_one_side);
    const Basis3 basis = basis3_from_yaw_pitch_roll(0.0f, 0.0f, 0.0f);
    mesh3_draw_oriented(df_collect(), &v, &mesh, vec3(0, 0, 0), 1.0f, &basis, &os);
    CHECK(df_collected() == 0);
    os.base.palette = PALETTE;
    mesh3_draw_oriented(df_collect(), &v, &mesh, vec3(0, 0, 0), 1.0f, &basis, &os);
    CHECK(df_collected() == drawn);
}

static void test_hud_3d(void)
{
    const RadarStyle rs = radar_style_default();
    CHECK(rs.radius > 0.0f && rs.range > 0.0f && rs.rim_segments >= 3 && rs.inner_segments >= 3 && df_color_ok(rs.marker));
    CHECK(rs.stalk_dim > 0.0f && rs.stalk_dim <= 1.0f && rs.stalk_max > 0.0f && rs.stalk_max <= 1.0f);
    const Basis3 b = basis3_from_yaw_pitch_roll(0.3f, 0.0f, 0.0f);
    Renderer *r = df_collect();
    Radar radar;
    radar_begin(&radar, r, vec2(200.0f, 880.0f), vec3(0, 0, 0), &b, &rs);
    const HudBlip blip = { .pos = vec3(300.0f, 40.0f, 500.0f), .color = { 1, 0.3f, 0.2f, 1 }, .size = 7.0f };
    radar_blips(&radar, r, &blip, 1, &rs);
    radar_marker(&radar, r, &rs);
    CHECK(df_collected() > 0);

    const ReticleStyle ts = reticle_style_default();
    CHECK(ts.width > 0.0f && ts.arm > 0.0f && ts.arm < 1.0f && ts.word == NULL && ts.lead_segments >= 3 && df_color_ok(ts.locked));
    reticle_brackets(df_collect(), vec2(960.0f, 540.0f), 40.0f, true, &ts);
    const Uint32 brackets = df_collected();
    reticle_lead(df_collect(), vec2(990.0f, 530.0f), &ts);
    CHECK(brackets > 0 && df_collected() > 0);
}

static void test_scene(void)
{
    Depth3Scene s;
    SDL_memset(&s, 0x7F, sizeof s);   /* garbage first: the default must write every field */
    depth3_scene_default(&s);
    CHECK(s.fov_x > 0.5f && s.fov_x < SDL_PI_F && s.near > 0.0f && s.time == 0.0f && s.light_count == 0);
    CHECK(s.yaw == 0.0f && s.pitch == 0.0f && s.eye.x == 0.0f && s.eye.y == 0.0f && s.eye.z == 0.0f);
    CHECK(s.sun_dir.y > 0.0f && df_color_ok(s.sun) && df_color_ok(s.ambient) && df_color_ok(s.fog) && df_color_ok(s.sky_zenith));
    CHECK(s.sky == DEPTH3_SKY_ATMOSPHERE && s.fog_density > 0.0f && s.fog_density < 0.1f);
    CHECK(s.shadow_map_size > 0 && s.shadow_range > 0.0f && s.shadow_far_range > s.shadow_range && s.shadow_depth > 0.0f);
    CHECK(s.shadow_strength > 0.0f && s.shadow_strength <= 1.0f && s.cloud_cover >= 0.0f && s.cloud_cover <= 1.0f);
    for (int i = 0; i < DEPTH3_MAX_DETAILS; i++) CHECK(s.detail_tile[i] > 0.0f);
    for (int i = 0; i < DEPTH3_MAX_LIGHTS; i++) CHECK(s.lights[i].radius == 0.0f);
}

static void test_quad_poses(void)
{
    const Props3QuadPose walk = props3_quad_pose_walk(1.0f, 0.8f);
    CHECK(walk.phase == 1.0f && walk.stride == 0.8f && walk.lunge == 0.0f && walk.fall == 0.0f && walk.head_pitch == 0.0f);
    const Props3QuadPose bite = props3_quad_pose_attack(1.0f, 0.8f, 0.5f);
    CHECK(bite.stride == 0.8f && SDL_fabsf(bite.lunge - 1.0f) < 0.001f);
    CHECK(props3_quad_pose_attack(0.0f, 0.0f, 0.0f).lunge == 0.0f);
    CHECK(props3_quad_pose_hurt(0.0f, 0.5f).head_pitch < 0.0f && props3_quad_pose_hurt(0.0f, 0.0f).head_pitch == 0.0f);
    CHECK(props3_quad_pose_dead(0.0f, 2.0f).fall == 1.0f && props3_quad_pose_dead(0.0f, 0.25f).fall == 0.25f);
    const Props3QuadPose dead = props3_quad_pose_dead(1.0f, 1.0f);
    const Props3QuadPose half = props3_quad_pose_mix(&walk, &dead, 0.5f);
    CHECK(half.phase == 1.0f && SDL_fabsf(half.stride - 0.4f) < 0.0001f && SDL_fabsf(half.fall - 0.5f) < 0.0001f);
    const Props3QuadPose same = props3_quad_pose_mix(&walk, &dead, 0.0f);
    CHECK(SDL_memcmp(&same, &walk, sizeof walk) == 0);

    /* Every maker's pose draws the hound, and the dead one lies lower than the standing one. */
    const Props3Quadruped q = props3_quadruped_default();
    const Frame3 root = frame3_yaw(vec3(0, 0, 0), 0.0f);
    const Props3QuadPose poses[4] = { walk, bite, props3_quad_pose_hurt(1.0f, 0.5f), dead };
    float top[4] = { 0 };
    for (int k = 0; k < 4; k++) {
        depth3_begin_collect(&df_d, df_depth_buffer, DF_DEPTH_CAPACITY);
        (void)depth3_begin(&df_d, NULL);
        props3_quadruped(&df_d, &root, &q, &poses[k]);
        CHECK(df_d.count > 100 && df_d.dropped == 0);
        top[k] = -1e9f;
        for (Uint32 i = 0; i < df_d.count; i++) top[k] = SDL_max(top[k], df_depth_buffer[i].y);
        depth3_end(&df_d, NULL, NULL);
    }
    CHECK(top[3] < top[0]);
}

int main(void)
{
    printf("test_defaults\n");
    test_land_and_body();
    test_map();
    test_2d_looks();
    test_rack_slots();
    test_land_3d();
    test_aim_and_chase();
    test_meshes();
    test_hud_3d();
    test_scene();
    test_quad_poses();
    return test_finish();
}
