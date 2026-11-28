/* =============================================================================
 * tests/test_physics.c: the engine's helpers that need no game and no window:
 * image lists and animation strips (render/art.h),
 * the height-map ground and its bodies (physics/ground.h), rooms of cells
 * (physics/tilemap.h) and the point-to-segment distance (core/math.h)
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "physics/ground.h"
#include "physics/tilemap.h"
#include "render/art.h"

static const float WIDTH = 1920.0f, FLOOR = 900.0f;
static const float DT = 1.0f / 60.0f;

/* A body's numbers for these tests: feet 40 below its middle. */
static BodyMove test_move(void)
{
    return (BodyMove){ .gravity = 2400.0f, .max_fall = 1500.0f, .max_climb = 1.0f, .snap = 12.0f, .feet = 40.0f, .min_x = 30.0f, .max_x = WIDTH - 30.0f };
}

static void steps(Body *b, const Ground *g, const BodyMove *m, int count)
{
    for (int i = 0; i < count; i++) body_step(b, g, m, DT);
}

static void test_ground_shape(void)
{
    Ground g;
    ground_flat(&g, WIDTH, FLOOR);
    CHECK(ground_y_at(&g, 0.0f) == FLOOR && ground_y_at(&g, 777.0f) == FLOOR && ground_y_at(&g, WIDTH) == FLOOR);
    CHECK(ground_y_at(&g, -500.0f) == FLOOR && ground_y_at(&g, WIDTH + 500.0f) == FLOOR);   /* past the ends: the end's height */
    /* A plateau 100 high from 800 to 1000 with ramps 200 wide. */
    ground_raise(&g, 800.0f, 1000.0f, 100.0f, 200.0f);
    CHECK(SDL_fabsf(ground_y_at(&g, 900.0f) - (FLOOR - 100.0f)) < 0.01f);   /* on top: 100 higher = a smaller y */
    CHECK(ground_y_at(&g, 400.0f) == FLOOR && ground_y_at(&g, 1400.0f) == FLOOR);   /* beyond the ramps: untouched */
    const float half_way = ground_y_at(&g, 700.0f);                         /* the middle of the left ramp */
    CHECK(half_way < FLOOR - 30.0f && half_way > FLOOR - 70.0f);
    /* The surface never jumps: between two points it is a straight line. */
    for (int i = 0; i < 640; i++) {
        const float x = (float)i * 3.0f;
        CHECK(SDL_fabsf(ground_y_at(&g, x + 3.0f) - ground_y_at(&g, x)) < 4.0f);
    }
    ground_raise(&g, 800.0f, 1000.0f, -100.0f, 200.0f);                     /* the same dug out again: flat */
    CHECK(SDL_fabsf(ground_y_at(&g, 900.0f) - FLOOR) < 0.01f);
}

static void test_falling_and_landing(void)
{
    Ground g;
    ground_flat(&g, WIDTH, FLOOR);
    BodyMove m = test_move();
    Body b = { .pos = { 500.0f, 200.0f } };
    body_step(&b, &g, &m, DT);
    CHECK(!b.on_ground && b.vel.y > 0.0f && b.pos.y > 200.0f && b.prev_pos.y == 200.0f);
    float last_speed = 0.0f;
    for (int i = 0; i < 20; i++) {              /* it falls faster and faster... */
        last_speed = b.vel.y;
        body_step(&b, &g, &m, DT);
        CHECK(b.vel.y > last_speed || b.on_ground);
    }
    steps(&b, &g, &m, 120);
    CHECK(b.on_ground && b.vel.y == 0.0f && b.pos.y == FLOOR - m.feet);   /* ...and stops with its feet on the surface */
    steps(&b, &g, &m, 600);
    CHECK(b.on_ground && b.pos.y == FLOOR - m.feet && b.pos.x == 500.0f);  /* standing still it stays put: no sinking, no drift */
    /* Never faster than max_fall, however far it falls. */
    Body high = { .pos = { 500.0f, -50000.0f } };
    steps(&high, &g, &m, 300);
    CHECK(high.vel.y == m.max_fall);
    /* A jump: up it goes, then back to the same spot. */
    b.vel.y = -900.0f;
    body_step(&b, &g, &m, DT);
    CHECK(!b.on_ground && b.pos.y < FLOOR - m.feet);
    float top = b.pos.y;
    for (int i = 0; i < 120 && !b.on_ground; i++) {
        body_step(&b, &g, &m, DT);
        top = SDL_min(top, b.pos.y);
    }
    CHECK(b.on_ground && b.pos.y == FLOOR - m.feet && (FLOOR - m.feet) - top > 120.0f);
}

static void test_slopes(void)
{
    BodyMove m = test_move();
    Ground g;
    /* A gentle hill (100 up over 300: at most 1 in 2): walked over, feet on the surface all the way. */
    ground_flat(&g, WIDTH, FLOOR);
    ground_raise(&g, 900.0f, 1000.0f, 100.0f, 300.0f);
    Body b = { .pos = { 300.0f, FLOOR - m.feet }, .on_ground = true };
    bool always_on = true;
    for (int i = 0; i < 400 && b.pos.x < 1500.0f; i++) {
        b.vel.x = 300.0f;
        body_step(&b, &g, &m, DT);
        always_on = always_on && b.on_ground && SDL_fabsf(b.pos.y + m.feet - ground_y_at(&g, b.pos.x)) < 0.01f;
    }
    CHECK(b.pos.x >= 1500.0f && always_on);

    /* A plateau with a steep side (150 up over 40): a wall when walked at... */
    ground_flat(&g, WIDTH, FLOOR);
    ground_raise(&g, 1000.0f, 1400.0f, 150.0f, 40.0f);
    b = (Body){ .pos = { 700.0f, FLOOR - m.feet }, .on_ground = true };
    for (int i = 0; i < 300; i++) {
        b.vel.x = 300.0f;
        body_step(&b, &g, &m, DT);
    }
    CHECK(b.pos.x < 1000.0f && b.on_ground && b.pos.y + m.feet > FLOOR - 40.0f);   /* stopped at its foot */
    /* ...but a jump gets onto it. */
    b.vel.y = -1000.0f;
    for (int i = 0; i < 300; i++) {
        b.vel.x = 300.0f;
        body_step(&b, &g, &m, DT);
        if (b.pos.x > 1100.0f) break;
    }
    b.vel.x = 0.0f;                               /* stop there and let it settle */
    steps(&b, &g, &m, 120);
    CHECK(b.pos.x > 1000.0f && b.on_ground && SDL_fabsf(b.pos.y + m.feet - (FLOOR - 150.0f)) < 1.0f);
    /* Walking off the far side it falls (in the air for a while), then lands on the low ground. */
    bool was_in_air = false;
    for (int i = 0; i < 400 && b.pos.x < 1600.0f; i++) {
        b.vel.x = 300.0f;
        body_step(&b, &g, &m, DT);
        was_in_air = was_in_air || !b.on_ground;
    }
    b.vel.x = 0.0f;
    steps(&b, &g, &m, 120);
    CHECK(was_in_air && b.on_ground && SDL_fabsf(b.pos.y + m.feet - FLOOR) < 0.01f);

    /* The stretch it may be in: never past min_x or max_x. */
    for (int i = 0; i < 600; i++) {
        b.vel.x = 900.0f;
        body_step(&b, &g, &m, DT);
    }
    CHECK(b.pos.x == m.max_x);
    for (int i = 0; i < 1200; i++) {
        b.vel.x = -900.0f;
        b.vel.y = b.on_ground ? -1000.0f : b.vel.y;   /* hopping all the way back over the plateau */
        body_step(&b, &g, &m, DT);
    }
    CHECK(b.pos.x == m.min_x);
}

/* core/math.h: the distance from a point to a segment (shots against things). */
static void test_segment_distance(void)
{
    const Vec2 a = { 0.0f, 0.0f }, b = { 10.0f, 0.0f };
    CHECK(segment_point_distance(a, b, vec2(5.0f, 3.0f)) == 3.0f);     /* beside the middle */
    CHECK(segment_point_distance(a, b, vec2(5.0f, 0.0f)) == 0.0f);     /* on it */
    CHECK(segment_point_distance(a, b, vec2(-4.0f, 3.0f)) == 5.0f);    /* past the start: the distance to the start (3-4-5) */
    CHECK(segment_point_distance(a, b, vec2(13.0f, -4.0f)) == 5.0f);   /* past the end */
    CHECK(segment_point_distance(a, a, vec2(3.0f, 4.0f)) == 5.0f);     /* a segment of no length is a point */
}

/* physics/tilemap.h: a room of cells, seen from above. */
static void test_tilemap(void)
{
    /* 8 x 5 cells of 100 units, its top-left corner at (50, 20):
     *   a pillar at column 4, row 2; the player's mark at column 2, row 2. */
    static const char *const ROOM[] = {
        "########",
        "#......#",
        "#.P.#..#",
        "#......#",
        "########",
    };
    Tilemap m;
    CHECK(tilemap_from_text(&m, ROOM, 5, 100.0f, vec2(50.0f, 20.0f)) && m.cols == 8 && m.rows == 5);
    /* Walls, floor, and the outside (solid, so nothing leaves the map). */
    CHECK(tilemap_solid_at(&m, vec2(60.0f, 30.0f)) && !tilemap_solid_at(&m, vec2(160.0f, 130.0f)));
    CHECK(tilemap_solid_at(&m, vec2(500.0f, 270.0f)) && tilemap_solid_at(&m, vec2(-5.0f, 100.0f)) && tilemap_solid_at(&m, vec2(100.0f, 9999.0f)));
    Vec2 start = { 0 };
    CHECK(tilemap_find(&m, 'P', &start) && start.x == 300.0f && start.y == 270.0f && !tilemap_find(&m, 'Z', &start));
    CHECK(tilemap_cell_center(&m, 0, 0).x == 100.0f && tilemap_cell_center(&m, 0, 0).y == 70.0f);
    /* A thing of half-size 30 walks right from the mark: the pillar stops it, flush against it. */
    Vec2 p = start;
    for (int i = 0; i < 100; i++) p = tilemap_move(&m, p, 30.0f, vec2(7.0f, 0.0f));
    CHECK(p.x > 400.0f && p.x <= 420.0f && p.y == start.y && !tilemap_box_blocked(&m, p, 30.0f));
    /* Pushing into the pillar at a slant, it slides down along it and on past it. */
    for (int i = 0; i < 100; i++) p = tilemap_move(&m, p, 30.0f, vec2(7.0f, 7.0f));
    CHECK(p.x > 550.0f && p.y > 300.0f && !tilemap_box_blocked(&m, p, 30.0f));
    /* It ends in the bottom-right corner of the floor and never enters a wall. */
    CHECK(p.x <= 720.0f && p.y <= 390.0f);
    /* Paths: across open floor is clear; through the pillar, or out through a wall, is blocked. */
    CHECK(!tilemap_path_blocked(&m, vec2(160.0f, 170.0f), vec2(740.0f, 170.0f)));
    CHECK(tilemap_path_blocked(&m, vec2(300.0f, 270.0f), vec2(700.0f, 270.0f)));
    CHECK(tilemap_path_blocked(&m, vec2(300.0f, 270.0f), vec2(300.0f, -200.0f)));
    /* A map that doesn't fit, or with ragged rows, is refused. */
    static const char *const RAGGED[] = { "####", "#.#" };
    CHECK(!tilemap_from_text(&m, RAGGED, 2, 100.0f, vec2(0.0f, 0.0f)) && m.cols == 0);
    CHECK(!tilemap_from_text(&m, ROOM, TILEMAP_ROWS_MAX + 1, 100.0f, vec2(0.0f, 0.0f)));
}

/* render/art.h: the parts that need no GPU. */
static void test_art(void)
{
    /* With no Art at all (as in every headless test) there is no picture: the caller draws vectors. */
    CHECK(art_get(NULL, ART_ICON_KILL) == NULL && art_dot(NULL) == NULL);
    /* An Art whose files were not found: still no picture, and never a crash. */
    static Art empty;   /* static: zeroed, and big (a texture per image) */
    empty.sprites_enabled = true;
    for (int i = 0; i < ART_COUNT; i++) CHECK(art_get(&empty, (ArtId)i) == NULL);
    CHECK(art_get(&empty, ART_COUNT) == NULL && art_get(&empty, (ArtId)-1) == NULL);
    /* Every image but the dot has a path under assets/, ending in .png; the icons keep their order. */
    for (int i = 0; i < ART_COUNT; i++) {
        const char *path = art_path((ArtId)i);
        if (i == ART_DOT) { CHECK(path == NULL); continue; }
        CHECK(path != NULL && SDL_strncmp(path, "assets/", 7) == 0 && SDL_strstr(path, ".png") != NULL);
    }
    CHECK(ART_ICON_SHIP - ART_ICON_KILL == 9 && art_path(ART_COUNT) == NULL);
    /* Animation strips: 4 frames at 10 a second. */
    CHECK(art_strip_frame(0.0f, 4, 10.0f, true) == 0 && art_strip_frame(0.05f, 4, 10.0f, true) == 0);
    CHECK(art_strip_frame(0.15f, 4, 10.0f, true) == 1 && art_strip_frame(0.35f, 4, 10.0f, true) == 3);
    CHECK(art_strip_frame(0.45f, 4, 10.0f, true) == 0);    /* looping: round again */
    CHECK(art_strip_frame(0.45f, 4, 10.0f, false) == 3 && art_strip_frame(99.0f, 4, 10.0f, false) == 3);   /* not looping: it stops on the last */
    CHECK(art_strip_frame(5.0f, 1, 10.0f, true) == 0 && art_strip_frame(-1.0f, 4, 10.0f, true) == 0 && art_strip_frame(1.0f, 4, 0.0f, true) == 0);
    for (int i = 0; i < 1000; i++) {                       /* never outside the strip */
        const int f = art_strip_frame((float)i * 0.037f, 6, 12.0f, true);
        CHECK(f >= 0 && f < 6);
    }
}

int main(void)
{
    printf("test_physics\n");
    test_art();
    test_tilemap();
    test_segment_distance();
    test_ground_shape();
    test_falling_and_landing();
    test_slopes();
    return test_finish();
}
