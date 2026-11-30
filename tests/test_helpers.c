/* =============================================================================
 * tests/test_helpers.c: the small shared helpers, with no window
 *
 * core/hash.h, core/noise.h, the easing helpers in core/math.h,
 * physics/wrap.h, the circles in render/neon.h, render/color.h, the large
 * HUD and share bars in ui/hud.h, the special-slot calls in ui/inventory.h
 * and render/backdrop_lights.h; a body (not a point) finding its way
 * through a maze (physics/flow.h, physics/tilemap.h: test_physics.c has
 * the rest of them, and is at its size limit); and the parts of
 * core/snap.h that need no GPU (the recorder's frame rate, waiting for a
 * game's moment); the benchmark's GPU numbers and the line it prints of
 * them (core/bench.h: test_systems.c has its histogram, and is at its size
 * limit); the frame pacing's arithmetic (core/pacing.h), the FRAME RATE,
 * VSYNC and PERFORMANCE settings through the save file (systems/save.h),
 * and the performance overlay's summary (ui/perf_overlay.h).
 *
 * These helpers were MOVED into the engine from the games, which must get
 * exactly the numbers they had (their replays and pictures depend on it).
 * So most tests here keep a copy of a game's original code, word for word,
 * and check that the engine's version gives the same bits: the same floats
 * (==, not "close"), the same vertices (memcmp of what a collecting
 * renderer gathered, render/renderer.h).
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/bench.h"
#include "core/heapcount.h"
#include "core/sort.h"
#include "core/hash.h"
#include "core/math.h"
#include "core/noise.h"
#include "core/pacing.h"
#include "core/snap.h"
#include "systems/save.h"
#include "ui/perf_overlay.h"
#include "physics/flow.h"
#include "physics/tilemap.h"
#include "physics/wrap.h"
#include "render/backdrop_lights.h"
#include "render/color.h"
#include "render/gpu_ledger.h"
#include "render/gpu_staging.h"
#include "render/neon.h"
#include "render/parallax.h"
#include "render/renderer.h"
#include "ui/hud.h"
#include "ui/inventory.h"

/* ---- copies of the games' originals -------------------------------------- */

/* The example games' and Neon Thicket's backdrop hash. */
static float orig_hash01(Uint32 i, Uint32 k)
{
    Uint32 h = i * 0x9E3779B1u ^ (k + 0x7F4A7C15u) * 0x85EBCA77u;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return (float)(h & 0xFFFFFFu) / (float)0x1000000u;
}

/* Neon Bulwark's (game/space.c). */
static Uint32 orig_hash_u32(Uint32 x)
{
    x ^= x >> 16;  x *= 0x7feb352dU;
    x ^= x >> 15;  x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

/* Neon Skimmer's land (game/land.c), with its grid of 256. */
enum { ORIG_CELLS = 256 };

static float orig_lattice(Uint64 seed, int octave, int i, int j)
{
    Uint64 h = seed ^ 0x9E3779B97F4A7C15ull;
    h ^= (Uint64)(Uint32)octave * 0xBF58476D1CE4E5B9ull;
    h ^= (Uint64)(Uint32)i * 0x94D049BB133111EBull;
    h ^= (Uint64)(Uint32)j * 0xD6E8FEB86659FD93ull;
    h ^= h >> 31; h *= 0x7FB5D329728EA185ull;
    h ^= h >> 27; h *= 0x81DADEF4BC2DD44Dull;
    h ^= h >> 33;
    return (float)(h >> 40) / (float)(1ull << 24);
}

static float orig_smooth(float t)
{
    return t * t * (3.0f - 2.0f * t);
}

static float orig_octave_value(Uint64 seed, int octave, int period, int i, int j)
{
    const int cells = ORIG_CELLS / period;
    const int li = i / period, lj = j / period;
    const float fx = orig_smooth((float)(i % period) / (float)period);
    const float fz = orig_smooth((float)(j % period) / (float)period);
    const float a = orig_lattice(seed, octave, li, lj);
    const float b = orig_lattice(seed, octave, (li + 1) % cells, lj);
    const float c = orig_lattice(seed, octave, li, (lj + 1) % cells);
    const float d = orig_lattice(seed, octave, (li + 1) % cells, (lj + 1) % cells);
    const float top = a + (b - a) * fx, bottom = c + (d - c) * fx;
    return top + (bottom - top) * fz;
}

static int orig_power_of_two_below(int n)
{
    int p = 1;
    while (p * 2 <= n && p * 2 <= ORIG_CELLS) p *= 2;
    return p;
}

/* Skimmer's noise() with its tune.land_* numbers as arguments. */
static float orig_noise(Uint64 seed, int octaves, int base_period, float roughness, int i, int j)
{
    int period = orig_power_of_two_below(base_period);
    float sum = 0.0f, amplitude = 1.0f, total = 0.0f;
    for (int o = 0; o < octaves && period >= 1; o++) {
        sum += orig_octave_value(seed, o, period, i, j) * amplitude;
        total += amplitude;
        amplitude *= roughness;
        period /= 2;
    }
    return total > 0.0f ? sum / total : 0.0f;
}

static int orig_land_wrap(int i) { return i & (ORIG_CELLS - 1); }
static int orig_land_delta(int a, int b) { return orig_land_wrap(b - a + ORIG_CELLS / 2) - ORIG_CELLS / 2; }

static float orig_land_noise(Uint64 seed, int salt, int period, int i, int j)
{
    return orig_octave_value(seed, salt, orig_power_of_two_below(period), orig_land_wrap(i), orig_land_wrap(j));
}

/* ---- hashes and noise ------------------------------------------------------- */

static void test_hashes(void)
{
    for (Uint32 i = 0; i < 3000; i += 7) {
        for (Uint32 k = 0; k < 9; k++) {
            CHECK(hash_01(i, k) == orig_hash01(i, k));
            CHECK(parallax_hash01(i, k) == hash_01(i, k));   /* the old name gives the same number */
        }
        CHECK(hash_mix_u32(i * 2654435761u) == orig_hash_u32(i * 2654435761u));
        CHECK(hash_mix01(i) == (float)(orig_hash_u32(i) & 0xFFFFFFu) / (float)0x1000000);
        CHECK(hash_mix01(i) >= 0.0f && hash_mix01(i) < 1.0f);
    }
    const Uint64 seeds[3] = { 1u, 0xDEADBEEFCAFEull, 987654321ull };
    for (int s = 0; s < 3; s++) {
        for (int i = -40; i < 300; i += 13) {
            for (int j = -40; j < 300; j += 17) {
                CHECK(hash_lattice01(seeds[s], s * 3, i, j) == orig_lattice(seeds[s], s * 3, i, j));
                CHECK(hash_lattice01(seeds[s], 1, i, j) >= 0.0f && hash_lattice01(seeds[s], 1, i, j) < 1.0f);
            }
        }
    }
    /* Neighbours are unrelated: a hash is not a gentle slope. */
    CHECK(hash_01(7u, 3u) != hash_01(8u, 3u) && hash_mix_u32(1u) != hash_mix_u32(2u));
}

static void test_noise(void)
{
    /* Skimmer's land: 256 corners, several realms' numbers (octaves, base period, roughness). */
    const struct { Uint64 seed; int octaves, period; float rough; } cases[] = {
        { 1u, 5, 64, 0.5f }, { 42u, 6, 48, 0.55f }, { 0x1234567890ull, 4, 100, 0.45f }, { 7u, 7, 300, 0.6f },
    };
    for (size_t c = 0; c < SDL_arraysize(cases); c++) {
        for (int j = 0; j < ORIG_CELLS; j += 3) {
            for (int i = 0; i < ORIG_CELLS; i += 5) {
                const float want = orig_noise(cases[c].seed, cases[c].octaves, cases[c].period, cases[c].rough, i, j);
                CHECK(noise_wrap_fractal(cases[c].seed, cases[c].octaves, cases[c].period, cases[c].rough, ORIG_CELLS, i, j) == want);
            }
        }
        /* land_noise: any corner, negative and past the edge too. */
        for (int i = -300; i < 600; i += 37) {
            CHECK(noise_wrap(cases[c].seed, 9, cases[c].period, ORIG_CELLS, i, i * 3 - 50) == orig_land_noise(cases[c].seed, 9, cases[c].period, i, i * 3 - 50));
        }
    }
    CHECK(noise_power_of_two_below(48, 256) == 32 && noise_power_of_two_below(0, 256) == 1 && noise_power_of_two_below(5000, 256) == 256);
    /* Another grid size: it wraps seamlessly (corner i and i + size are one corner) and stays in 0..1. */
    for (int i = 0; i < 64; i++) {
        const float v = noise_wrap(99u, 0, 16, 64, i, 5);
        CHECK(v == noise_wrap(99u, 0, 16, 64, i + 64, 5 - 64) && v >= 0.0f && v <= 1.0f);
        const float f = noise_wrap_fractal(99u, 4, 32, 0.5f, 64, i, 63 - i);
        CHECK(f >= 0.0f && f <= 1.0f);
    }
    CHECK(noise_wrap_fractal(3u, 0, 32, 0.5f, 64, 1, 1) == 0.0f);   /* no octaves: nothing */
}

/* ---- easing and wrapping ---------------------------------------------------- */

static void test_easing(void)
{
    CHECK(smoothstepf(0.0f) == 0.0f && smoothstepf(1.0f) == 1.0f && smoothstepf(0.5f) == 0.5f);
    for (int i = 0; i <= 100; i++) {
        const float t = (float)i / 100.0f;
        CHECK(smoothstepf(t) == t * t * (3.0f - 2.0f * t));   /* the form written out by hand before */
    }
    CHECK(approachf(0.0f, 10.0f, 3.0f) == 3.0f && approachf(9.0f, 10.0f, 3.0f) == 10.0f);
    CHECK(approachf(10.0f, 0.0f, 4.0f) == 6.0f && approachf(1.0f, 0.0f, 4.0f) == 0.0f && approachf(5.0f, 5.0f, 1.0f) == 5.0f);
    const float rate = 6.5f, dt = 1.0f / 60.0f;
    CHECK(ease_share(rate, dt) == 1.0f - SDL_expf(-rate * dt));
    CHECK(ease_share(0.0f, dt) == 0.0f && ease_share(rate, dt) > 0.0f && ease_share(rate, dt) < 1.0f);
}

static void test_wrap(void)
{
    const float size = 1000.0f;
    CHECK(wrap_floor(1250.0f, size) == 250.0f && wrap_floor(-250.0f, size) == 750.0f && wrap_floor(-3250.0f, size) == 750.0f);
    float pos = 1010.0f, prev = 995.0f;
    wrap_once(&pos, &prev, size);
    CHECK(pos == 10.0f && prev == -5.0f);   /* last tick's place moves with it: no streak across the world */
    pos = -4.0f; prev = 3.0f;
    wrap_once(&pos, &prev, size);
    CHECK(pos == 996.0f && prev == 1003.0f);
    /* The short way round, across the edge. */
    CHECK(wrap_delta_round(990.0f, 10.0f, size) == 20.0f && wrap_delta_round(10.0f, 990.0f, size) == -20.0f);
    CHECK(wrap_delta_fmod(990.0f, 10.0f, size) == 20.0f && wrap_delta_fmod(10.0f, 990.0f, size) == -20.0f);
    /* Far apart: the round form is right, the fmod form goes wrong beyond -1.5 widths (its known limit). */
    CHECK(wrap_delta_round(2500.0f, 10.0f, size) == 10.0f - 2500.0f + 3.0f * size - size);
    CHECK(wrap_delta_fmod(2500.0f, 10.0f, size) != wrap_delta_round(2500.0f, 10.0f, size));
    /* The nearest copy, both ways (the same copy; equal here, where nothing rounds). */
    CHECK(wrap_near_round(10.0f, 990.0f, size) == 1010.0f && wrap_shift_round(10.0f, 990.0f, size) == 1010.0f);
    CHECK(wrap_near_round(500.0f, 400.0f, size) == 500.0f && wrap_shift_round(-1500.0f, 400.0f, size) == 500.0f);
    const Vec3 p = vec3(5.0f, 77.0f, 995.0f), eye = vec3(990.0f, 10.0f, 3.0f);
    const Vec3 a = wrap_near_round_xz(p, eye, size), b = wrap_shift_round_xz(p, eye, size);
    CHECK(a.x == 1005.0f && a.z == -5.0f && a.y == eye.y + (p.y - eye.y));
    CHECK(b.x == 1005.0f && b.z == -5.0f && b.y == 77.0f);
    CHECK(wrap_share(250.0f, size) == 0.25f);
    /* Whole numbers on a power-of-two grid: Skimmer's land_wrap and land_delta. */
    for (int i = -600; i < 600; i += 7) {
        CHECK(wrap_int_pow2(i, ORIG_CELLS) == orig_land_wrap(i));
        CHECK(wrap_int_delta_pow2(i, 37, ORIG_CELLS) == orig_land_delta(i, 37));
    }
    CHECK(wrap_int_delta_pow2(250, 3, 256) == 9 && wrap_int_delta_pow2(3, 250, 256) == -9);
}

/* ---- drawing: copies of the games' circles and bars ------------------------- */

static Renderer g_r;                        /* static: a Renderer is big */
static Vertex g_want[8192], g_got[8192];    /* the test owns these; the renderer borrows them */

static void collect(Vertex *buffer)
{
    renderer_begin_collect(&g_r, buffer, 8192u);
}

/* True if the two batches collected so far hold the same vertices, bit for bit. */
static bool same_batch(Uint32 want_count, Uint32 got_count)
{
    return want_count == got_count && want_count > 0 && SDL_memcmp(g_want, g_got, (size_t)want_count * sizeof g_want[0]) == 0;
}

static Uint32 collected(void)
{
    Uint32 n = 0;
    (void)renderer_collected(&g_r, &n);
    return n;
}

/* Neon Bulwark's pickup ring (24 pieces) and Neon Skimmer's lock ring (16). */
static void orig_bulwark_ring(Renderer *r, Vec2 c, float radius, Color col)
{
    enum { SEGMENTS = 24 };
    for (int i = 0; i < SEGMENTS; i++) {
        float a0 = (float)i / (float)SEGMENTS * 2.0f * SDL_PI_F;
        float a1 = (float)(i + 1) / (float)SEGMENTS * 2.0f * SDL_PI_F;
        neon_line(r, vec2(c.x + SDL_cosf(a0) * radius, c.y + SDL_sinf(a0) * radius),
                     vec2(c.x + SDL_cosf(a1) * radius, c.y + SDL_sinf(a1) * radius), 2.0f, col);
    }
}

static void orig_skimmer_ring(Renderer *r, Vec2 s, float radius, float width, Color c)
{
    enum { SIDES = 16 };
    for (int k = 0; k < SIDES; k++) {
        const float a0 = (float)k * 2.0f * SDL_PI_F / (float)SIDES, a1 = (float)(k + 1) * 2.0f * SDL_PI_F / (float)SIDES;
        neon_line(r, vec2(s.x + SDL_cosf(a0) * radius, s.y + SDL_sinf(a0) * radius),
                  vec2(s.x + SDL_cosf(a1) * radius, s.y + SDL_sinf(a1) * radius), width, c);
    }
}

/* The orbit example's radar ring (renderer_line, not neon). */
static void orig_orbit_ring(Renderer *r, Vec2 c, float radius, int n, float width, Color color)
{
    for (int k = 0; k < n; k++) {
        const float a0 = (float)k / (float)n * 2.0f * SDL_PI_F, a1 = (float)(k + 1) / (float)n * 2.0f * SDL_PI_F;
        renderer_line(r, vec2(c.x + radius * SDL_cosf(a0), c.y + radius * SDL_sinf(a0)), vec2(c.x + radius * SDL_cosf(a1), c.y + radius * SDL_sinf(a1)), width, color);
    }
}

/* Neon Thicket's bead (world_draw_ngon) and combo timer (hud.c draw_ring, 40 pieces). */
static void orig_thicket_ngon(Renderer *r, Vec2 c, float radius, int n, float turn, float width, Color color)
{
    Vec2 pts[12];
    n = SDL_clamp(n, 3, 12);
    for (int i = 0; i < n; i++) {
        float a = turn + (float)i * 2.0f * SDL_PI_F / (float)n;
        pts[i] = vec2(SDL_cosf(a) * radius, SDL_sinf(a) * radius);
    }
    neon_poly(r, pts, n, c, width, color);
}

static void orig_thicket_arc(Renderer *r, Vec2 c, float radius, float fraction, Color color)
{
    enum { PIECES = 40 };
    int n = (int)((float)PIECES * SDL_clamp(fraction, 0.0f, 1.0f) + 0.5f);
    Vec2 last = vec2(c.x, c.y - radius);
    for (int i = 1; i <= n; i++) {
        float a = (float)i / (float)PIECES * 2.0f * SDL_PI_F;
        Vec2 next = vec2(c.x + SDL_sinf(a) * radius, c.y - SDL_cosf(a) * radius);
        neon_line(r, last, next, 2.5f, color);
        last = next;
    }
}

/* Neon Bulwark's blast (hazard.c draw_ring, 20 pieces a half). */
static void orig_bulwark_dome(Renderer *r, Vec2 c, float radius, float width, Color color, bool full)
{
    enum { SEGMENTS = 20 };
    int steps = full ? 2 * SEGMENTS : SEGMENTS;
    Vec2 prev = vec2(c.x - radius, c.y);
    for (int i = 1; i <= steps; i++) {
        float a = SDL_PI_F * (float)i / (float)SEGMENTS;
        Vec2 p = vec2(c.x - radius * SDL_cosf(a), c.y - radius * SDL_sinf(a));
        neon_line(r, prev, p, width, color);
        prev = p;
    }
}

static void test_circles(void)
{
    const Color col = { 0.3f, 0.9f, 1.0f, 1.0f };
    const Vec2 c = vec2(812.25f, 333.5f);
    Uint32 n_want = 0;
#define SAME_DRAWING(original, engine) do { collect(g_want); original; n_want = collected(); \
                                            collect(g_got); engine; CHECK(same_batch(n_want, collected())); } while (0)
    SAME_DRAWING(orig_bulwark_ring(&g_r, c, 37.3f, col), neon_ring(&g_r, c, 37.3f, 24, 2.0f, col));
    SAME_DRAWING(orig_skimmer_ring(&g_r, c, 14.0f, 1.7f, col), neon_ring(&g_r, c, 14.0f, 16, 1.7f, col));
    SAME_DRAWING(orig_orbit_ring(&g_r, c, 120.0f, 40, 1.5f, col), neon_ring_plain(&g_r, c, 120.0f, 40, 1.5f, col));
    SAME_DRAWING(orig_orbit_ring(&g_r, c, 12.0f, 16, 2.0f, col), neon_ring_plain(&g_r, c, 12.0f, 16, 2.0f, col));
    for (int n = 3; n <= 12; n++) {
        SAME_DRAWING(orig_thicket_ngon(&g_r, c, 21.5f, n, 0.37f * (float)n, 2.2f, col), neon_ngon(&g_r, c, 21.5f, n, 0.37f * (float)n, 2.2f, col));
    }
    for (int k = 1; k <= 10; k++) {
        const float f = (float)k * 0.1f - 0.03f;
        SAME_DRAWING(orig_thicket_arc(&g_r, c, 44.0f, f, col), neon_arc(&g_r, c, 44.0f, f, 40, 2.5f, col));
    }
    SAME_DRAWING(orig_bulwark_dome(&g_r, c, 60.0f, 3.0f, col, false), neon_dome(&g_r, c, 60.0f, 20, 3.0f, col, false));
    SAME_DRAWING(orig_bulwark_dome(&g_r, c, 60.0f, 3.0f, col, true), neon_dome(&g_r, c, 60.0f, 20, 3.0f, col, true));
    /* A ring of n pieces is n lines; an empty arc draws nothing. */
    collect(g_got);
    neon_ring(&g_r, c, 10.0f, 8, 1.0f, col);
    const Uint32 eight = collected();
    collect(g_got);
    neon_ring(&g_r, c, 10.0f, 16, 1.0f, col);
    CHECK(eight > 0 && collected() == 2u * eight);
    collect(g_got);
    neon_arc(&g_r, c, 10.0f, 0.0f, 40, 1.0f, col);
    CHECK(collected() == 0);
    /* Colours: the ends, and halfway on each of the four. */
    const Color a = { 0.0f, 1.0f, 0.2f, 0.0f }, b = { 1.0f, 0.0f, 0.6f, 1.0f };
    const Color m = color_lerp(a, b, 0.5f), e = color_lerp(a, b, 1.0f);
    CHECK(m.r == 0.5f && m.g == 0.5f && SDL_fabsf(m.b - 0.4f) < 1e-6f && m.a == 0.5f);
    CHECK(e.r == b.r && e.g == b.g && e.b == b.b && e.a == b.a && color_lerp(a, b, 0.0f).g == a.g);
}

/* Neon Skimmer's fuel gauge (world_draw.c), as a function of its numbers. */
static void orig_skimmer_gauge(Renderer *r, float share, float time, float size, float y)
{
    const Color HUD_COLOR = { 0.3f, 0.9f, 1.0f, 1.0f }, HUD_DIM = { 0.3f, 0.6f, 0.8f, 0.8f }, HUD_WARN = { 1.0f, 0.3f, 0.25f, 1.0f };
    const float gw = 360.0f, gh = size * 0.8f, cx = (float)GAME_WIDTH * 0.5f, gy = y - gh * 0.5f;
    const bool low = share < 0.2f;
    const bool blink = low && !r->style.reduce_flashing && SDL_fmodf(time, 0.5f) < 0.25f;
    const Color bar = low ? (blink ? color_scale(HUD_WARN, 0.4f) : HUD_WARN) : HUD_COLOR;
    renderer_rect(r, vec2(cx - gw * 0.5f + gw * share * 0.5f, gy), gw * share, gh, color_with_alpha(bar, 0.8f));
    const Vec2 frame[4] = { { -gw * 0.5f, -gh * 0.5f }, { gw * 0.5f, -gh * 0.5f }, { gw * 0.5f, gh * 0.5f }, { -gw * 0.5f, gh * 0.5f } };
    neon_poly(r, frame, 4, vec2(cx, gy), 1.5f, HUD_DIM);
}

/* The orbit example's bar (hud_draw.c, before it moved to hud_bar). */
static void orig_orbit_bar(Renderer *r, Vec2 left, float w, float h, float share, Color c)
{
    const Color HUD_DIM = { 0.3f, 0.6f, 0.8f, 0.8f };
    share = clampf(share, 0.0f, 1.0f);
    renderer_rect(r, vec2(left.x + w * share * 0.5f, left.y), w * share, h, color_with_alpha(c, 0.75f));
    const Vec2 frame[4] = { { 0.0f, -h * 0.5f }, { w, -h * 0.5f }, { w, h * 0.5f }, { 0.0f, h * 0.5f } };
    neon_poly(r, frame, 4, left, 1.5f, HUD_DIM);
}

/* Neon Bulwark's boss bar (hud.c): the frame first, padded; the fill only above 0. */
static void orig_bulwark_bar(Renderer *r, float cx, float y, float width, float height, float pad, float frame_w, float health, Color fill)
{
    Color frame = { 0.8f, 0.4f, 1.0f, 0.8f };
    const Vec2 box[4] = {
        { -width * 0.5f - pad, -height * 0.5f - pad }, { width * 0.5f + pad, -height * 0.5f - pad },
        {  width * 0.5f + pad,  height * 0.5f + pad }, { -width * 0.5f - pad, height * 0.5f + pad },
    };
    neon_poly(r, box, 4, vec2(cx, y), frame_w, frame);
    if (health > 0.0f) {
        float fill_w = width * health;
        renderer_rect(r, vec2(cx - width * 0.5f + fill_w * 0.5f, y), fill_w, height, fill);
    }
}

static void test_hud_sizes(void)
{
    collect(g_got);
    CHECK(hud_size(&g_r, 30.0f, 1.25f) == 30.0f && hud_size_scale(&g_r, 1.25f) == 1.0f);
    g_r.style.hud_large = true;
    CHECK(hud_size(&g_r, 30.0f, 1.25f) == 30.0f * 1.25f && hud_size_scale(&g_r, 1.25f) == 1.25f);
    /* Growing away from an edge: Bulwark's from_left and from_right, with the edge 40 in. */
    const float edge = 40.0f, right = (float)GAME_WIDTH - edge, s = 1.25f;
    CHECK(hud_grow(100.0f, edge, s) == edge + (100.0f - edge) * s);
    CHECK(hud_grow(1800.0f, right, s) == right - (right - 1800.0f) * s);
    CHECK(hud_grow(500.0f, 500.0f, 3.0f) == 500.0f);
}

static void test_hud_bars(void)
{
    /* Skimmer's fuel gauge: full, half, and low (both halves of the blink, and steady with reduce flashing). */
    const HudBarStyle fuel = { .centred = true, .fill = { 0.3f, 0.9f, 1.0f, 1.0f }, .fill_alpha = 0.8f,
                               .frame = { 0.3f, 0.6f, 0.8f, 0.8f }, .frame_width = 1.5f,
                               .low_share = 0.2f, .low = { 1.0f, 0.3f, 0.25f, 1.0f }, .blink_period = 0.5f, .blink_dim = 0.4f };
    const float size = 21.0f, y = 1040.0f, shares[4] = { 1.0f, 0.5f, 0.1f, 0.1f }, times[4] = { 0.0f, 0.3f, 0.1f, 0.4f };
    for (int flashing = 0; flashing < 2; flashing++) {
        for (int k = 0; k < 4; k++) {
            Uint32 n_want = 0;
            collect(g_want);
            g_r.style.reduce_flashing = flashing == 1;
            orig_skimmer_gauge(&g_r, shares[k], times[k], size, y);
            n_want = collected();
            collect(g_got);
            g_r.style.reduce_flashing = flashing == 1;
            const float gh = size * 0.8f;
            hud_bar(&g_r, vec2((float)GAME_WIDTH * 0.5f, y - gh * 0.5f), 360.0f, gh, shares[k], times[k], &fuel);
            CHECK(same_batch(n_want, collected()));
        }
    }
    /* The orbit example's bar, from its left end. */
    const Color c = { 1.0f, 0.6f, 0.2f, 1.0f };
    const HudBarStyle orbit = { .fill = c, .fill_alpha = 0.75f, .frame = { 0.3f, 0.6f, 0.8f, 0.8f }, .frame_width = 1.5f };
    for (int k = 1; k <= 4; k++) {
        const float share = (float)k * 0.3f;   /* the last one over 1: clamped */
        collect(g_want);
        orig_orbit_bar(&g_r, vec2(64.5f, 900.25f), 260.0f, 13.0f, share, c);
        const Uint32 n_want = collected();
        collect(g_got);
        hud_bar(&g_r, vec2(64.5f, 900.25f), 260.0f, 13.0f, share, 0.0f, &orbit);
        CHECK(same_batch(n_want, collected()));
    }
    /* Bulwark's boss bar: the frame under the fill, padded; nothing filled at 0. */
    const Color fill = { 0.2f, 1.0f, 1.0f, 1.0f };
    const HudBarStyle boss = { .centred = true, .fill = fill, .frame = { 0.8f, 0.4f, 1.0f, 0.8f }, .frame_width = 2.0f,
                               .frame_pad = 4.0f, .frame_under = true };
    for (int k = 0; k <= 3; k++) {
        const float health = (float)k / 3.0f;
        collect(g_want);
        orig_bulwark_bar(&g_r, 960.0f, 120.0f, 700.0f, 14.0f, 4.0f, 2.0f, health, fill);
        const Uint32 n_want = collected();
        collect(g_got);
        hud_bar(&g_r, vec2(960.0f, 120.0f), 700.0f, 14.0f, health, 0.0f, &boss);
        CHECK(same_batch(n_want, collected()));
    }
    /* A box under the bar and nothing else: one rectangle for it, one for the fill. */
    const HudBarStyle plain = { .centred = true, .fill = fill, .back = { 0.0f, 0.0f, 0.0f, 0.5f }, .back_grow = 4.0f };
    collect(g_got);
    hud_bar(&g_r, vec2(100.0f, 100.0f), 50.0f, 6.0f, 0.5f, 0.0f, &plain);
    const Uint32 two = collected();
    collect(g_got);
    renderer_rect(&g_r, vec2(100.0f, 100.0f), 54.0f, 10.0f, plain.back);
    CHECK(two == 2u * collected());
}

/* Neon Bulwark's special slots (game/storage.c), with ints for its PickupType. */
typedef struct OrigStorage { int slots[4]; int count, capacity, selected; } OrigStorage;

static bool orig_storage_add(OrigStorage *s, int type)
{
    if (s->count >= s->capacity) return false;
    s->slots[s->count++] = type;
    return true;
}

static bool orig_storage_cycle(OrigStorage *s, int dir)
{
    if (s->count < 2) return false;
    s->selected = (s->selected + dir + s->count) % s->count;
    return true;
}

static void orig_storage_remove_selected(OrigStorage *s)
{
    if (s->count == 0) return;
    int after = s->count - s->selected - 1;
    SDL_memmove(&s->slots[s->selected], &s->slots[s->selected + 1], (size_t)after * sizeof s->slots[0]);
    s->count--;
    if (s->selected >= s->count) s->selected = s->count > 0 ? s->count - 1 : 0;
}

static void test_inventory_slots(void)
{
    /* The engine's own meaning is unchanged: a zeroed or cleared inventory holds INVENTORY_MAX, nothing in hand. */
    Inventory inv;
    SDL_memset(&inv, 0, sizeof inv);
    inventory_clear(&inv);
    CHECK(inventory_capacity(&inv) == INVENTORY_MAX && inv.selected == -1);
    for (int i = 0; i < INVENTORY_MAX; i++) CHECK(inventory_add(&inv, i));
    CHECK(!inventory_add(&inv, 99) && inv.selected == -1);
    int item = -5;
    CHECK(!inventory_selected_item(&inv, &item) && item == -5 && !inventory_remove_selected(&inv));
    CHECK(inventory_cycle(&inv, -1) && inv.selected == INVENTORY_MAX - 1 && inventory_cycle(&inv, 1) && inv.selected == 0);
    CHECK(inventory_remove_selected(&inv) && inv.selected == -1 && inv.count == INVENTORY_MAX - 1 && inv.items[0] == 1);

    /* Bulwark's slots: 3, the first caught in hand; a long run of the same moves on both, always equal. */
    OrigStorage st = { .capacity = 3 };
    inventory_setup(&inv, 3, true);
    Uint32 h = 12345u;
    for (int step = 0; step < 4000; step++) {
        h = hash_mix_u32(h + (Uint32)step);
        const int what = (int)(h % 7u);
        if (step == 2000) { st.capacity = 4; inventory_set_capacity(&inv, 4); }   /* the BIGGER STORAGE upgrade */
        if (what <= 2) CHECK(orig_storage_add(&st, (int)(h >> 8) % 6) == inventory_add(&inv, (int)(h >> 8) % 6));
        else if (what == 3) CHECK(orig_storage_cycle(&st, 1) == inventory_cycle(&inv, 1));
        else if (what == 4) CHECK(orig_storage_cycle(&st, -1) == inventory_cycle(&inv, -1));
        else if (what == 5) { orig_storage_remove_selected(&st); (void)inventory_remove_selected(&inv); }
        else if (st.count > 0) { CHECK(inventory_selected_item(&inv, &item) && item == st.slots[st.selected]); }
        CHECK(inv.count == st.count && inventory_capacity(&inv) == st.capacity);
        /* The one difference: empty, Bulwark says slot 0 and the engine -1 (nothing in hand). */
        CHECK(inv.selected == (st.count > 0 ? st.selected : -1));
        for (int k = 0; k < st.count; k++) CHECK(inv.items[k] == st.slots[k]);
    }
    /* inventory_clear sets every field (an Inventory just declared holds rubbish): the full size, no hand rule;
     * inventory_setup gives them again. A capacity out of range is the full size. */
    SDL_memset(&inv, 0xA5, sizeof inv);
    inventory_clear(&inv);
    CHECK(inventory_capacity(&inv) == INVENTORY_MAX && !inv.keep_in_hand && inv.count == 0 && inv.selected == -1);
    inventory_setup(&inv, 4, true);
    CHECK(inventory_capacity(&inv) == 4 && inv.keep_in_hand && inv.count == 0 && inv.selected == -1);
    inventory_set_capacity(&inv, 0);
    CHECK(inventory_capacity(&inv) == INVENTORY_MAX);
    inventory_set_capacity(&inv, INVENTORY_MAX + 1);
    CHECK(inventory_capacity(&inv) == INVENTORY_MAX);
}

/* ---- the menu backdrop -------------------------------------------------------- */

/* The example games' backdrop (game/backdrop.c before it moved), with the
 * numbers of their tuning files in place of tune.*. */
static const float B_MOTE_SPEED = 22.0f, B_MOTE_SWAY = 26.0f, B_MOTE_SIZE = 12.0f, B_MOTE_ALPHA = 0.55f, B_MARGIN = 40.0f;
static const float B_FF_SIZE = 26.0f, B_FF_ALPHA = 0.9f, B_FF_WANDER = 70.0f, B_FF_SPEED = 0.35f, B_FF_BLINK = 0.3f;
static const float B_SP_FALL = 30.0f, B_SP_WIDTH = 120.0f, B_SP_SIZE = 8.0f, B_SP_ALPHA = 0.5f;
static const Color B_MOTE_COLORS[] = { { 0.25f, 0.9f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.85f, 1.0f }, { 0.7f, 0.6f, 1.0f, 1.0f } };
static const Color B_FIREFLY_COLORS[] = { { 0.75f, 1.0f, 0.35f, 1.0f }, { 1.0f, 0.8f, 0.3f, 1.0f } };
static const Color B_SPORE_COLOR = { 1.0f, 0.75f, 0.9f, 1.0f };

static void orig_motes(Renderer *r, const Texture *dot, float t, float strength, const Color *colors)
{
    const float h = (float)GAME_HEIGHT + 2.0f * B_MARGIN;
    for (Uint32 i = 0; i < 90; i++) {
        float speed = B_MOTE_SPEED * (0.4f + orig_hash01(i, 1));
        float y0    = orig_hash01(i, 2) * h;
        float y     = (float)GAME_HEIGHT + B_MARGIN - SDL_fmodf(y0 + t * speed, h);
        float sway  = B_MOTE_SWAY * SDL_sinf(t * (0.2f + orig_hash01(i, 3) * 0.3f) + orig_hash01(i, 4) * 6.283f);
        float x     = orig_hash01(i, 0) * (float)GAME_WIDTH + sway;
        float size  = B_MOTE_SIZE * (0.5f + orig_hash01(i, 5));
        float lit   = 0.5f + 0.5f * SDL_sinf(t * (0.5f + orig_hash01(i, 6)) + orig_hash01(i, 7) * 6.283f);
        Color c     = colors[i % 3];
        c.a         = B_MOTE_ALPHA * (0.35f + 0.65f * lit) * strength;
        renderer_sprite(r, dot, vec2(x, y), size, size, 0.0f, c);
    }
}

static float orig_blink(float t, Uint32 i)
{
    float rate = B_FF_BLINK * (0.6f + 0.8f * orig_hash01(i, 6));
    float s = SDL_sinf((t * rate + orig_hash01(i, 7)) * SDL_PI_F);
    float s2 = s * s, s4 = s2 * s2, s8 = s4 * s4;
    return s8 * s8;
}

static void orig_fireflies(Renderer *r, const Texture *dot, float t, float strength)
{
    for (Uint32 n = 0; n < 26; n++) {
        Uint32 i = 1000 + n;
        float sp = B_FF_SPEED * (0.6f + 0.8f * orig_hash01(i, 2));
        float wx = SDL_sinf(t * sp + orig_hash01(i, 3) * 6.283f) * 0.7f + SDL_sinf(t * sp * 2.3f + 1.3f) * 0.3f;
        float wy = SDL_cosf(t * sp * 0.8f + orig_hash01(i, 4) * 6.283f) * 0.7f + SDL_sinf(t * sp * 1.7f + 4.1f) * 0.3f;
        Vec2  p  = vec2(orig_hash01(i, 0) * (float)GAME_WIDTH + wx * B_FF_WANDER,
                        orig_hash01(i, 1) * (float)GAME_HEIGHT + wy * B_FF_WANDER);
        float lit  = 0.08f + 0.92f * orig_blink(t, i);
        Color c    = B_FIREFLY_COLORS[n % 2];
        float size = B_FF_SIZE * (0.7f + 0.6f * orig_hash01(i, 5));
        renderer_glow(r, p, size * (0.6f + 0.6f * lit), color_with_alpha(c, B_FF_ALPHA * lit * 0.5f * strength));
        renderer_sprite(r, dot, p, size * 0.35f, size * 0.35f, 0.0f, color_with_alpha(c, B_FF_ALPHA * lit * strength));
    }
}

static void orig_spores(Renderer *r, const Texture *dot, float t, float strength)
{
    enum { SPORE_STREAMS = 4, SPORES_PER_STREAM = 14 };
    const float h = (float)GAME_HEIGHT + 2.0f * B_MARGIN;
    for (Uint32 s = 0; s < SPORE_STREAMS; s++) {
        Uint32 si = 2000 + s;
        float lane   = ((float)s + 0.5f) / (float)SPORE_STREAMS * (float)GAME_WIDTH;
        float centre = lane + SDL_sinf(t * 0.05f * (0.7f + orig_hash01(si, 0)) + orig_hash01(si, 1) * 6.283f) * (float)GAME_WIDTH * 0.12f;
        for (Uint32 n = 0; n < SPORES_PER_STREAM; n++) {
            Uint32 i = 3000 + s * SPORES_PER_STREAM + n;
            float speed = B_SP_FALL * (0.7f + 0.6f * orig_hash01(i, 0));
            float y = SDL_fmodf(orig_hash01(i, 1) * h + t * speed, h) - B_MARGIN;
            float swirl = SDL_sinf(t * (0.6f + orig_hash01(i, 2)) + orig_hash01(i, 3) * 6.283f);
            float x = centre + (orig_hash01(i, 4) - 0.5f) * B_SP_WIDTH + swirl * B_SP_WIDTH * 0.3f;
            float size = B_SP_SIZE * (0.6f + 0.8f * orig_hash01(i, 5));
            float lit  = 0.6f + 0.4f * swirl;
            renderer_sprite(r, dot, vec2(x, y), size, size, 0.0f, color_with_alpha(B_SPORE_COLOR, B_SP_ALPHA * lit * strength));
        }
    }
}

static void test_backdrop_lights(void)
{
    const Texture dot = renderer_test_texture(0, 32, 32);
    const BackdropLights style = backdrop_lights_defaults();
    const Color other[3] = { { 1.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f, 1.0f } };
    const Uint64 ticks[4] = { 0u, 1u, 777u, 216000u };   /* 216000: an hour of menus */
    for (int k = 0; k < 4; k++) {
        const float t = ((float)ticks[k] + 0.375f) * GAME_TICK_DT;
        CHECK(backdrop_lights_time(ticks[k], 0.375f) == t);
        for (int pass = 0; pass < 2; pass++) {
            const Color *lights = pass == 0 ? B_MOTE_COLORS : other;
            const float strength = pass == 0 ? 1.0f : 0.35f;
            collect(g_want);
            orig_motes(&g_r, &dot, t, strength, lights);
            orig_spores(&g_r, &dot, t, strength);
            orig_fireflies(&g_r, &dot, t, strength);
            const Uint32 n_want = collected();
            collect(g_got);
            backdrop_lights_motes(&g_r, &dot, t, strength, pass == 0 ? NULL : other, &style);
            backdrop_lights_spores(&g_r, &dot, t, strength, &style);
            backdrop_lights_fireflies(&g_r, &dot, t, strength, &style);
            CHECK(same_batch(n_want, collected()));
        }
    }
    /* No art (so no dot), or no strength: nothing drawn. None of a kind: none of it. */
    collect(g_got);
    backdrop_lights_draw(&g_r, NULL, 10u, 0.0f, 1.0f, NULL, &style);
    CHECK(collected() == 0);
    BackdropLights none = style;
    none.motes = 0;
    none.fireflies = 0;
    none.spore_streams = 0;
    collect(g_got);
    backdrop_lights_motes(&g_r, &dot, 1.0f, 1.0f, NULL, &none);
    backdrop_lights_spores(&g_r, &dot, 1.0f, 1.0f, &none);
    backdrop_lights_fireflies(&g_r, &dot, 1.0f, 1.0f, &none);
    CHECK(collected() == 0);
}

/* The moment a fake game says yes to (snap_wait's 'ctx': a bool here). */
static bool fake_moment(const void *ctx)
{
    return *(const bool *)ctx;
}

/* core/snap.h without a GPU: NEON_SNAP_FPS's reading, the fixed step it
 * gives a recording, and a run held until the game's moment. The Snap is
 * set up by hand as snap_start would leave it; no frame here reaches the
 * renderer (the recording starts at 1 s and every frame tested is before
 * it), so a NULL one is never touched. */
static void test_snap(void)
{
    CHECK(snap_parse_fps(NULL) == SNAP_REC_FPS && snap_parse_fps("25") == 25 && snap_parse_fps("120") == 120);
    CHECK(snap_parse_fps("0") == SNAP_REC_FPS && snap_parse_fps("121") == SNAP_REC_FPS);
    CHECK(snap_parse_fps("25fps") == SNAP_REC_FPS && snap_parse_fps("") == SNAP_REC_FPS);

    Snap s;
    SDL_zero(s);
    CHECK(snap_fixed_step(&s) == 0.0f && snap_frame(&s, NULL));   /* inactive: nothing to do */
    bool moment = false;
    snap_wait(&s, fake_moment, &moment);
    CHECK(!snap_waiting(&s));                                      /* an inactive run is never held */

    s.active = s.rec = true;                                       /* a recording from 1 s, for 1 s */
    s.rec_start = 1.0f;
    s.rec_seconds = 1.0f;
    CHECK(snap_fixed_step(&s) == 1.0f / (float)SNAP_REC_FPS);     /* no rate given: the default */
    s.rec_fps = 25;
    CHECK(snap_fixed_step(&s) == 1.0f / 25.0f);
    snap_wait(&s, fake_moment, &moment);
    CHECK(snap_waiting(&s));
    for (int i = 0; i < 40; i++) CHECK(snap_frame(&s, NULL));      /* held: no frame counts */
    CHECK(snap_waiting(&s) && s.rec_frame == 0 && s.wait_frames == 40);
    moment = true;
    CHECK(snap_frame(&s, NULL) && !snap_waiting(&s) && s.rec_frame == 1);   /* that frame is the run's first */
    moment = false;                                                 /* once started it stays started */
    for (int i = 0; i < 23; i++) CHECK(snap_frame(&s, NULL));
    CHECK(!snap_waiting(&s) && s.rec_frame == 24);                 /* 24 frames: 0.96 s, still before the start */
}

/* tilemap_box_path_blocked and flow_direction_body: a square body, not a
 * point, walks straight where it fits, and through a maze of corridors one
 * cell wide without ever catching a corner. */
static void test_body_in_maze(void)
{
    static const char *const PILLAR[] = {
        "######",
        "#....#",
        "#.#..#",
        "#....#",
        "######",
    };
    static Tilemap m;       /* static: a Tilemap is 9 KB, a FlowField 18 KB */
    static FlowField f;
    CHECK(tilemap_from_text(&m, PILLAR, 5, 100.0f, vec2(0.0f, 0.0f)));
    /* The pillar is cell (2, 2): x and y 200..300. A line that passes 10
     * units above its corner is clear for a point but not for a body 60 wide;
     * along row 1 there is room for both, and a body of size 0 is a point. */
    const Vec2 a = vec2(150.0f, 150.0f), past_corner = vec2(450.0f, 230.0f), along = vec2(450.0f, 150.0f);
    CHECK(!tilemap_path_blocked(&m, a, past_corner) && tilemap_box_path_blocked(&m, a, past_corner, 30.0f));
    CHECK(!tilemap_box_path_blocked(&m, a, along, 30.0f) && !tilemap_box_path_blocked(&m, a, past_corner, 0.0f));
    CHECK(tilemap_box_path_blocked(&m, a, vec2(150.0f, 450.0f), 30.0f));   /* into the wall at the bottom */

    /* A winding maze, every corridor one cell (60) wide; a body 40 wide
     * starts off-centre in the bottom corner and must reach the top one. */
    static const char *const MAZE[] = {
        "###########",
        "#.........#",
        "#########.#",
        "#.........#",
        "#.#########",
        "#.........#",
        "#########.#",
        "#.........#",
        "###########",
    };
    CHECK(tilemap_from_text(&m, MAZE, 9, 60.0f, vec2(0.0f, 0.0f)));
    const float half = 20.0f, step = 3.0f;
    flow_build(&f, &m, tilemap_cell_center(&m, 1, 1));
    Vec2 p = vec2_add(tilemap_cell_center(&m, 1, 7), vec2(-9.0f, 9.0f));
    CHECK(flow_steps(&f, &m, p) == 38);
    int moves = 0;
    bool always_full = true;   /* every move covered its whole step: no wall ever stopped it */
    while (flow_steps(&f, &m, p) > 0 && moves < 5000) {
        const Vec2 way = flow_direction_body(&f, &m, p, half);
        CHECK(way.x == 0.0f || way.y == 0.0f);                               /* along an axis */
        const Vec2 next = tilemap_move(&m, p, half, vec2_scale(way, step));
        always_full = always_full && SDL_fabsf(vec2_length(vec2_sub(next, p)) - step) < 0.01f;
        p = next;
        moves++;
    }
    /* 38 cells of 60 units at 3 a move is 800 moves, and a few to line up. */
    CHECK(always_full && flow_steps(&f, &m, p) == 0 && moves < 840);
    CHECK(flow_direction_body(&f, &m, p, half).x == 0.0f && flow_direction_body(&f, &m, p, half).y == 0.0f);
    /* The point version heads for the next cell's middle on a slant: the
     * same body, off-centre at the first turn, catches the wall's corner. */
    p = vec2_add(tilemap_cell_center(&m, 9, 7), vec2(-15.0f, 15.0f));
    bool stopped = false;
    for (int i = 0; i < 40; i++) {
        const Vec2 next = tilemap_move(&m, p, half, vec2_scale(flow_direction(&f, &m, p), step));
        stopped = stopped || vec2_length(vec2_sub(next, p)) < step - 0.01f;
        p = next;
    }
    CHECK(stopped);
}

/* The benchmark's GPU numbers (core/bench.h, "gpu" and "bound by"): the
 * CPU's own time leaves out the waits; a pipelined run is decided by the
 * swapchain wait, a serialised one by the two times side by side; the report
 * lines say so, and the depth pass's peaks come out as reported. */
static void test_bench_gpu(void)
{
    /* Pipelined, CPU-bound: 8 ms frames of 6 ms update + draw, almost no wait. */
    static BenchStats cpu;
    for (int i = 0; i < 10; i++) {
        const BenchFrame f = { .frame_ms = 8.0, .update_ms = 1.0, .draw_ms = 5.0, .submit_ms = 0.5, .wait_ms = 0.1,
                               .pass_vertices = (Uint32)(1000 * i), .pass_capacity = 262144, .pass_dropped = (i == 3) ? 6u : 0u };
        bench_stats_add(&cpu, &f, 10, 1);
    }
    CHECK(SDL_fabs(bench_cpu_ms(&cpu) - 6.4) < 1e-9);
    CHECK(bench_bound_by(&cpu, true) == BENCH_BOUND_CPU);
    CHECK(cpu.max_pass_vertices == 9000 && cpu.pass_capacity == 262144 && cpu.pass_dropped == 6);
    char line[256];
    bench_format_gpu(&cpu, true, line, sizeof line);
    CHECK(SDL_strstr(line, "cpu 6.40 ms") != NULL && SDL_strstr(line, "bound by: the CPU") != NULL);
    CHECK(SDL_strstr(line, "gpu still busy at 0 % of frames ready") != NULL && SDL_strstr(line, "(1 % of the frame)") != NULL);
    bench_format_pass(&cpu, line, sizeof line);
    CHECK(SDL_strcmp(line, "depth pass: vertices 9000 / 262144, dropped 6") == 0);

    /* Pipelined, waiting 4 of 10 ms for the swapchain: the GPU, or the
     * display when vsync stayed on. */
    static BenchStats gpu;
    const BenchFrame g = { .frame_ms = 10.0, .update_ms = 1.0, .draw_ms = 1.0, .submit_ms = 5.0, .wait_ms = 4.0, .gpu_behind = true };
    for (int i = 0; i < 10; i++) bench_stats_add(&gpu, &g, 10, 1);
    CHECK(bench_bound_by(&gpu, true) == BENCH_BOUND_GPU && bench_bound_by(&gpu, false) == BENCH_BOUND_DISPLAY);
    CHECK(SDL_fabs(bench_cpu_ms(&gpu) - 3.0) < 1e-9);
    bench_format_pass(&gpu, line, sizeof line);
    CHECK(line[0] == '\0');   /* no depth pass reported: no line */
    /* A middling wait (10 %) is neither. */
    static BenchStats mid;
    const BenchFrame m = { .frame_ms = 10.0, .update_ms = 4.0, .draw_ms = 4.0, .submit_ms = 2.0, .wait_ms = 1.0 };
    bench_stats_add(&mid, &m, 0, 0);
    CHECK(bench_bound_by(&mid, true) == BENCH_BOUND_BOTH);

    /* Serialised: the GPU's 5 ms (inside submit) against the CPU's 3. */
    static BenchStats ser;
    const BenchFrame s = { .frame_ms = 8.0, .update_ms = 1.0, .draw_ms = 1.5, .submit_ms = 5.5, .gpu_ms = 5.0, .gpu_measured = true };
    for (int i = 0; i < 4; i++) bench_stats_add(&ser, &s, 0, 0);
    CHECK(ser.gpu_frames == 4 && SDL_fabs(bench_cpu_ms(&ser) - 3.0) < 1e-9);
    CHECK(bench_bound_by(&ser, true) == BENCH_BOUND_GPU);
    bench_format_gpu(&ser, true, line, sizeof line);
    CHECK(SDL_strstr(line, "gpu ~5.00 ms") != NULL && SDL_strstr(line, "submit to done") != NULL && SDL_strstr(line, "the GPU") != NULL);
    /* Close together (3.0 against 3.2): both. A small buffer is cut, still ended. */
    static BenchStats close;
    const BenchFrame c = { .frame_ms = 6.2, .update_ms = 1.0, .draw_ms = 2.0, .submit_ms = 3.2, .gpu_ms = 3.2, .gpu_measured = true };
    bench_stats_add(&close, &c, 0, 0);
    CHECK(bench_bound_by(&close, true) == BENCH_BOUND_BOTH);
    char tiny[8];
    bench_format_gpu(&close, true, tiny, sizeof tiny);
    CHECK(SDL_strlen(tiny) == sizeof tiny - 1);
    CHECK(SDL_strcmp(bench_bound_name(BENCH_BOUND_UNKNOWN), "unknown") == 0);

    /* The culling's line: averages a frame; none reported, no line. */
    static BenchStats culled;
    BenchFrame cf = { .frame_ms = 5.0, .cull = { 700, 230, 410, 400, 120, 250 } };
    bench_stats_add(&culled, &cf, 0, 0);
    cf.cull[1] = 232;
    bench_stats_add(&culled, &cf, 0, 0);
    bench_format_cull(&culled, line, sizeof line);
    CHECK(SDL_strcmp(line, "culling, a frame: mesh copies 700, drawn 231 main, 410 shadow | ground blocks 400, drawn 120 main, 250 shadow") == 0);
    bench_format_cull(&gpu, line, sizeof line);
    CHECK(line[0] == '\0');
    /* NEON_BENCH_SKIP's list. */
    CHECK(bench_parse_skip(NULL) == 0 && bench_parse_skip("") == 0);
    CHECK(bench_parse_skip("shadow,bloom") == (RENDERER_SKIP_SHADOW | RENDERER_SKIP_BLOOM));
    CHECK(bench_parse_skip("meshes,,terrain,nonsense,cull") == (RENDERER_SKIP_MESHES | RENDERER_SKIP_TERRAIN | RENDERER_SKIP_CULL));
    CHECK(bench_parse_skip("stream,depth") == (RENDERER_SKIP_STREAM | RENDERER_SKIP_DEPTH));
    CHECK(bench_parse_skip("shadows") == 0);   /* whole names only */
    /* NEON_BENCH_PARTS: the runs, and the line that splits the frame by part. */
    CHECK(bench_part_skip(0) == 0 && bench_part_skip(1) == RENDERER_SKIP_SHADOW && bench_part_skip(BENCH_PARTS) == 0);
    CHECK(SDL_strcmp(bench_part_name(0), "whole") == 0 && SDL_strcmp(bench_part_name(-1), "") == 0);
    Uint32 every = 0;
    for (int p = 1; p < BENCH_PARTS; p++) every |= bench_part_skip(p);
    CHECK(every == (RENDERER_SKIP_SHADOW | RENDERER_SKIP_MESHES | RENDERER_SKIP_TERRAIN | RENDERER_SKIP_STREAM | RENDERER_SKIP_DEPTH |
                    RENDERER_SKIP_BLOOM | RENDERER_SKIP_CULL));
    const double runs[BENCH_PARTS] = { 3.0, 2.2, 2.5, 2.75, 3.0, 0.5, 2.9, 3.5 };
    char parts_line[512];
    bench_format_parts(runs, true, parts_line, sizeof parts_line);
    CHECK(SDL_strcmp(parts_line, "where the time goes (gpu ms a frame): whole 3.00 | shadow maps 0.80 | meshes 0.50 | ground 0.25 | "
                                 "streamed 0.00 | 3D pass 2.50 | bloom 0.10 | culling saves 0.50") == 0);
    bench_format_parts(runs, false, tiny, sizeof tiny);   /* cut short, never past the end */
    CHECK(SDL_strlen(tiny) == sizeof tiny - 1);
}

/* The deadline schedule (core/pacing.h): early frames sleep to the next
 * deadline, which is always the last one plus the period (no drift); a
 * frame a little late keeps the schedule, one more than a period late starts
 * it again from now; no period, or the first frame, starts at once. */
static void test_pacing_schedule(void)
{
    const Uint64 ms = 1000000, period = 16666667;   /* 60 a second, in ns */
    PaceStep s = pacing_step(5 * ms, 0, period);     /* the first frame */
    CHECK(s.sleep_ns == 0 && s.deadline_ns == 5 * ms && !s.resynced);
    s = pacing_step(10 * ms, 5 * ms, period);        /* 5 ms of work: sleep the rest */
    CHECK(s.sleep_ns == 5 * ms + period - 10 * ms && s.deadline_ns == 5 * ms + period);
    /* A hundred frames of uneven work land exactly on the schedule. */
    Uint64 deadline = 1000 * ms;
    for (int i = 0; i < 100; i++) {
        const Uint64 now = deadline + (Uint64)(i % 7) * ms;   /* 0 .. 6 ms of work after the last start */
        s = pacing_step(now, deadline, period);
        CHECK(s.deadline_ns == deadline + period && now + s.sleep_ns == s.deadline_ns);
        deadline = s.deadline_ns;
    }
    CHECK(deadline == 1000 * ms + 100 * period);
    /* 3 ms late: no sleep, but the deadline stays on the schedule. */
    s = pacing_step(deadline + period + 3 * ms, deadline, period);
    CHECK(s.sleep_ns == 0 && s.deadline_ns == deadline + period && !s.resynced);
    /* Two periods late (a window drag): start again from now. */
    s = pacing_step(deadline + 3 * period, deadline, period);
    CHECK(s.sleep_ns == 0 && s.deadline_ns == deadline + 3 * period && s.resynced);
    s = pacing_step(deadline + ms, deadline, 0);     /* no timer */
    CHECK(s.sleep_ns == 0 && s.deadline_ns == deadline + ms);
    /* The spin before a deadline: twice the OS sleep's lateness and 50 us, within its limits. */
    CHECK(pacing_spin_margin(60000) == 170000 && pacing_spin_margin(0) == PACE_SPIN_MIN_NS);
    CHECK(pacing_spin_margin(10 * ms) == PACE_SPIN_MAX_NS);
    /* A real sleep of 2 ms lands on its deadline (never before it). */
    const Uint64 due = SDL_GetTicksNS() + 2 * ms;
    (void)pacing_sleep_until(due, pacing_spin_margin(PACE_LATE_START_NS));
    CHECK(SDL_GetTicksNS() >= due);
}

/* The plan: which present mode and which timer for each cap, display and
 * window state; the snap that keeps one tick a frame. */
static void test_pacing_plan(void)
{
    const Uint64 p60 = SDL_NS_PER_SECOND / 60;
    PaceInput in = { .cap = PACE_CAP_60, .vsync = true, .refresh_hz = 144.0f, .unfocused_hz = 30, .hidden_hz = 10,
                     .mailbox_ok = true, .immediate_ok = true };
    PacePlan p = pacing_plan(&in);   /* 60 on 144 Hz: MAILBOX and the timer */
    CHECK(p.present == SDL_GPU_PRESENTMODE_MAILBOX && p.period_ns == p60 && p.draw && p.target_hz == 60.0f && !p.backstop);
    in.mailbox_ok = false;           /* no MAILBOX: VSYNC and the timer */
    p = pacing_plan(&in);
    CHECK(p.present == SDL_GPU_PRESENTMODE_VSYNC && p.period_ns == p60);
    in.refresh_hz = 59.95f;          /* at the refresh: vsync alone */
    p = pacing_plan(&in);
    CHECK(p.present == SDL_GPU_PRESENTMODE_VSYNC && p.backstop && SDL_fabs(p.snap_seconds - 1.0 / 59.95) < 1e-6);
    CHECK(p.period_ns < SDL_NS_PER_SECOND * 100 / 5995 && p.period_ns > SDL_NS_PER_SECOND * 100 / 6300);   /* the backstop: a little faster */
    in.cap = PACE_CAP_DISPLAY;  in.refresh_hz = 144.0f;
    p = pacing_plan(&in);
    CHECK(p.present == SDL_GPU_PRESENTMODE_VSYNC && p.backstop && p.target_hz == 144.0f);
    in.refresh_hz = 0.0f;            /* the display does not say: 60 is assumed */
    CHECK(pacing_plan(&in).target_hz == 60.0f);
    in.refresh_hz = 144.0f;  in.mailbox_ok = true;  in.cap = PACE_CAP_UNLIMITED;
    p = pacing_plan(&in);            /* unlimited with vsync: MAILBOX, no timer, no snap */
    CHECK(p.present == SDL_GPU_PRESENTMODE_MAILBOX && p.period_ns == 0 && p.snap_seconds == 0.0);
    in.vsync = false;                /* vsync off: IMMEDIATE */
    CHECK(pacing_plan(&in).present == SDL_GPU_PRESENTMODE_IMMEDIATE);
    in.cap = PACE_CAP_240;  in.immediate_ok = false;
    p = pacing_plan(&in);            /* over the refresh, vsync off: MAILBOX and the timer */
    CHECK(p.present == SDL_GPU_PRESENTMODE_MAILBOX && p.period_ns == SDL_NS_PER_SECOND / 240);
    in.unfocused = true;             /* unfocused: the lower cap */
    CHECK(pacing_plan(&in).period_ns == SDL_NS_PER_SECOND / 30);
    in.hidden = true;                /* hidden: no drawing, ten wakes a second */
    p = pacing_plan(&in);
    CHECK(!p.draw && p.period_ns == SDL_NS_PER_SECOND / 10 && p.snap_seconds == 0.0 && !p.backstop);
    CHECK(pacing_cap_hz(PACE_CAP_144) == 144 && pacing_cap_hz(PACE_CAP_UNLIMITED) == 0 && pacing_cap_hz(99) == 0);
    CHECK(SDL_strcmp(pacing_cap_word(PACE_CAP_DEFAULT), "60") == 0 && SDL_strcmp(pacing_cap_word(-1), "?") == 0);

    /* The snap: near 1/60 is 1/60 exactly, near 1/30 two ticks; a 59.95 Hz
     * display counts as one tick; 144 is left alone unless near its own. */
    const double tick = 1.0 / 60.0;
    CHECK(pacing_snap(0.0168, 1.0 / 60.0, tick) == tick);
    CHECK(pacing_snap(0.0331, 1.0 / 30.0, tick) == 2.0 * tick);
    CHECK(pacing_snap(0.01668, 1.0 / 59.95, tick) == tick);
    CHECK(pacing_snap(0.0335, 1.0 / 60.0, tick) == 2.0 * tick);   /* a refresh missed: two */
    CHECK(pacing_snap(0.0069, 1.0 / 144.0, tick) == 1.0 / 144.0);
    CHECK(pacing_snap(0.0120, 1.0 / 144.0, tick) == 0.0120);      /* between: as measured */
    CHECK(pacing_snap(0.0083, 1.0 / 120.0, tick) == tick / 2.0);
    CHECK(pacing_snap(0.0123, 0.0, tick) == 0.0123);              /* no nominal length */
    /* A 30 cap gives exactly two ticks a frame, frame after frame. */
    double acc = 0.0;
    int ticks = 0;
    for (int f = 0; f < 300; f++) {
        acc += pacing_snap(f % 2 ? 0.0329 : 0.0338, 1.0 / 30.0, tick);
        int n = 0;
        while (acc >= tick) { acc -= tick; n++; }
        ticks += n;
        CHECK(n == 2);
    }
    CHECK(ticks == 600);
}

/* The FRAME RATE, VSYNC and PERFORMANCE settings: 60, on and off for a new
 * player; through the save text and back; out-of-range numbers clamped. */
static void test_pacing_settings(void)
{
    static SaveData a, b;   /* static: a SaveData holds every binding (a few KB) */
    save_defaults(&a);
    CHECK(a.settings.frame_cap == PACE_CAP_60 && a.settings.vsync && !a.settings.show_perf);
    a.settings.frame_cap = PACE_CAP_144;
    a.settings.vsync = false;
    a.settings.show_perf = true;
    static char text[SAVE_TEXT_MAX];
    CHECK(save_format(&a, text, sizeof text) > 0);
    CHECK(SDL_strstr(text, "frame_cap = 6\n") != NULL && SDL_strstr(text, "vsync = 0\n") != NULL);
    save_defaults(&b);
    save_parse(&b, text);
    CHECK(b.settings.frame_cap == PACE_CAP_144 && !b.settings.vsync && b.settings.show_perf);
    save_parse(&b, "frame_cap = 99\n");
    CHECK(b.settings.frame_cap == PACE_CAP_UNLIMITED);
    save_parse(&b, "frame_cap = -4\n");
    CHECK(b.settings.frame_cap == PACE_CAP_DISPLAY);
}

/* The overlay's summary: the frames of the last second, their average and
 * p99, from a ring that has wrapped. */
static void test_perf_summary(void)
{
    static PerfSample ring[PERF_HISTORY];
    int head = 0, count = 0;
    for (int i = 0; i < 1500; i++) {   /* more than the ring holds: it wraps */
        ring[head] = (PerfSample){ .frame_ms = (i % 100 == 0) ? 40.0f : 10.0f, .cpu_ms = 2.0f, .wait_ms = 1.0f, .pace_ms = 5.0f };
        head = (head + 1) % PERF_HISTORY;
        count = SDL_min(count + 1, (int)PERF_HISTORY);
    }
    const PerfSummary s = perf_overlay_summarise(ring, PERF_HISTORY, head, count, 1000.0);
    /* Newest first: 99 frames of 10 ms, then the 40 ms one (frame 1400)
     * passes the second: 100 frames, one slow, so the p99 (the second
     * slowest of 100) is 10 ms and the max 40. */
    CHECK(s.frames == 100 && s.max_ms == 40.0f && s.p99_ms == 10.0f);
    CHECK(SDL_fabsf(s.cpu_ms - 2.0f) < 1e-5f && SDL_fabsf(s.pace_ms - 5.0f) < 1e-5f);
    CHECK(SDL_fabsf(s.fps - (float)(100.0 * 1000.0 / 1030.0)) < 0.01f);
    /* 1024 frames, the 11 slowest at 30 ms: more than 1 %, so the p99 is 30. */
    for (int i = 0; i < PERF_HISTORY; i++) ring[i] = (PerfSample){ .frame_ms = i < 11 ? 30.0f : 1.0f };
    const PerfSummary t = perf_overlay_summarise(ring, PERF_HISTORY, 0, PERF_HISTORY, 2000.0);
    CHECK(t.frames == PERF_HISTORY && t.p99_ms == 30.0f && t.max_ms == 30.0f);
    /* The GPU's average counts only the frames it was timed on (below 0: not). */
    CHECK(t.gpu_ms == 0.0f);   /* designated initialisers left gpu_ms 0: timed, at 0 ms */
    for (int i = 0; i < PERF_HISTORY; i++) ring[i] = (PerfSample){ .frame_ms = 10.0f, .gpu_ms = (i % 2) ? 4.0f : -1.0f };
    CHECK(SDL_fabsf(perf_overlay_summarise(ring, PERF_HISTORY, 0, PERF_HISTORY, 1000.0).gpu_ms - 4.0f) < 1e-5f);
    for (int i = 0; i < PERF_HISTORY; i++) ring[i].gpu_ms = -1.0f;
    CHECK(perf_overlay_summarise(ring, PERF_HISTORY, 0, PERF_HISTORY, 1000.0).gpu_ms < 0.0f);
    const PerfSummary none = perf_overlay_summarise(ring, PERF_HISTORY, 0, 0, 1000.0);
    CHECK(none.frames == 0 && none.fps == 0.0f);
/* The GPU ledger (render/gpu_ledger.h), headless: made-up handles stand for
 * GPU objects. Counts and bytes by kind and tag, the hash table through many
 * makes and releases (in another order), a frame's churn, bad releases, and
 * the leak report naming what a game forgot. */
static void test_gpu_ledger(void)
{
    gpu_ledger_reset();
    static Uint8 fake[3000];   /* addresses only: the ledger never reads them */
    for (int i = 0; i < 3000; i++) {
        const GpuKind kind = i % 3 == 0 ? GPU_KIND_TEXTURE : GPU_KIND_BUFFER;
        CHECK(gpu_ledger_note_create(kind, i % 2 ? "test.odd" : "test.even", 100, &fake[i]));
    }
    GpuLedgerTotals t;
    gpu_ledger_totals(&t);
    CHECK(t.count == 3000 && t.bytes == 300000 && t.live[GPU_KIND_TEXTURE] == 1000 && t.live[GPU_KIND_BUFFER] == 2000);
    CHECK(t.frame_created == 0);   /* the frame is not closed yet */
    gpu_ledger_frame_end();
    gpu_ledger_totals(&t);
    CHECK(t.frame_created == 3000 && t.frame_created_bytes == 300000);
    CHECK(!gpu_ledger_note_create(GPU_KIND_BUFFER, "test.odd", 1, &fake[1]));   /* already alive */
    /* Released backwards, all but every hundredth; every lookup still finds its object. */
    for (int i = 2999; i >= 0; i--) {
        if (i % 100 == 0) continue;
        const GpuKind kind = i % 3 == 0 ? GPU_KIND_TEXTURE : GPU_KIND_BUFFER;
        CHECK(gpu_ledger_note_release(kind, &fake[i]));
    }
    gpu_ledger_frame_end();
    gpu_ledger_totals(&t);
    CHECK(t.count == 30 && t.bytes == 3000 && t.peak_bytes == 300000 && t.frame_created == 0 && t.frame_released == 2970);
    CHECK(!gpu_ledger_note_release(GPU_KIND_BUFFER, &fake[1]));      /* released already */
    CHECK(!gpu_ledger_note_release(GPU_KIND_BUFFER, &fake[0]));      /* a texture, not a buffer */
    gpu_ledger_totals(&t);
    CHECK(t.bad_releases == 3);   /* the make above and these two */
    CHECK(gpu_ledger_tag_count() == 2);
    GpuLedgerTag tag;
    REQUIRE(gpu_ledger_tag(0, &tag));
    CHECK(SDL_strcmp(tag.tag, "test.even") == 0 && tag.live == 30 && tag.created == 1500 && tag.peak_bytes == 150000);
    CHECK(!gpu_ledger_tag(2, &tag));
    CHECK(gpu_ledger_report_leaks() == 30 && gpu_ledger_leaked() == 30);
    for (int i = 0; i < 3000; i += 100) CHECK(gpu_ledger_note_release(i % 3 == 0 ? GPU_KIND_TEXTURE : GPU_KIND_BUFFER, &fake[i]));
    CHECK(gpu_ledger_report_leaks() == 0 && gpu_ledger_live_bytes() == 0 && gpu_ledger_live_count() == 0);
    char line[256];
    gpu_ledger_format(line, sizeof line);
    CHECK(SDL_strstr(line, "gpu memory: 0.0 MB in 0 buffers / 0 textures") != NULL && SDL_strstr(line, "peak 0.3 MB") != NULL);

    /* A texture's bytes: every level, every layer, times the samples. */
    const SDL_GPUTextureCreateInfo rgba = { .type = SDL_GPU_TEXTURETYPE_2D, .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                                            .width = 8, .height = 4, .layer_count_or_depth = 1, .num_levels = 4 };
    CHECK(gpu_ledger_texture_bytes(&rgba) == (8 * 4 + 4 * 2 + 2 * 1 + 1 * 1) * 4);
    SDL_GPUTextureCreateInfo msaa = rgba;
    msaa.num_levels = 1;
    msaa.layer_count_or_depth = 3;
    msaa.type = SDL_GPU_TEXTURETYPE_2D_ARRAY;
    msaa.sample_count = SDL_GPU_SAMPLECOUNT_4;
    CHECK(gpu_ledger_texture_bytes(&msaa) == 8 * 4 * 4 * 3 * 4);
    gpu_ledger_reset();
}

/* CHURN: the same 64 objects made and released 200 times over (as a driver
 * hands back the same addresses), in a different order each round. Nothing
 * may grow: every round ends with nothing alive, the peak stays one round's
 * bytes, every release finds its object (the hash table's backward shift
 * leaves no dead slots behind), and each closed frame says 64 made. */
static void test_gpu_ledger_churn(void)
{
    gpu_ledger_reset();
    enum { OBJECTS = 64, ROUNDS = 200, BYTES = 1000 };
    static Uint8 fake[OBJECTS];
    bool clean = true, found = true, frames = true;
    for (int round = 0; round < ROUNDS; round++) {
        for (int i = 0; i < OBJECTS; i++) {
            const GpuKind kind = i % 4 == 0 ? GPU_KIND_TRANSFER : GPU_KIND_BUFFER;
            found = found && gpu_ledger_note_create(kind, "test.churn", BYTES, &fake[(i * 7 + round) % OBJECTS]);
        }
        for (int i = 0; i < OBJECTS; i++) {
            const int at = (i * 13 + round * 5) % OBJECTS;   /* another order: 13 and 64 share no factor */
            const int made = ((at - round) % OBJECTS + OBJECTS) * 55 % OBJECTS;   /* 55 = 7's inverse mod 64: the i that made it */
            found = found && gpu_ledger_note_release(made % 4 == 0 ? GPU_KIND_TRANSFER : GPU_KIND_BUFFER, &fake[at]);
        }
        gpu_ledger_frame_end();
        GpuLedgerTotals t;
        gpu_ledger_totals(&t);
        clean = clean && t.count == 0 && t.bytes == 0 && t.untracked == 0 && t.bad_releases == 0;
        frames = frames && t.frame_created == OBJECTS && t.frame_released == OBJECTS && t.frame_created_bytes == OBJECTS * BYTES;
    }
    CHECK(found && clean && frames);
    GpuLedgerTotals t;
    gpu_ledger_totals(&t);
    CHECK(t.created == OBJECTS * ROUNDS && t.released == OBJECTS * ROUNDS && t.peak_bytes == OBJECTS * BYTES);
    CHECK(gpu_ledger_tag_count() == 1 && gpu_ledger_report_leaks() == 0);
    /* A frame that makes nothing reads 0: what a steady game loop must show. */
    gpu_ledger_frame_end();
    gpu_ledger_totals(&t);
    CHECK(t.frame_created == 0 && t.frame_released == 0);
    gpu_ledger_reset();
}

/* The heap counter (core/heapcount.h): installed here as main installs it,
 * a frame's allocations counted, frees balance the blocks alive. */
static void test_heapcount(void)
{
    if (!heapcount_installed()) return;   /* SDL refused: nothing to check */
    heapcount_frame_end();
    const Sint64 live = heapcount_live();
    void *a = SDL_malloc(16), *b = SDL_calloc(4, 4), *c = SDL_realloc(NULL, 8);
    c = SDL_realloc(c, 32);   /* a reallocation: traffic, not a new block */
    heapcount_frame_end();
    CHECK(heapcount_last_frame() == 4);
    CHECK(heapcount_live() == live + 3);
    SDL_free(a);
    SDL_free(b);
    SDL_free(c);
    SDL_free(NULL);   /* not a block */
    heapcount_frame_end();
    CHECK(heapcount_last_frame() == 0 && heapcount_live() == live);
    CHECK(heapcount_rss_bytes() > 0);   /* Linux: /proc/self/statm */
}

static int by_value_then_index(const void *a, const void *b)
{
    const int *x = a, *y = b;   /* pairs: value, index */
    if (x[0] != y[0]) return x[0] < y[0] ? -1 : 1;
    return (x[1] > y[1]) - (x[1] < y[1]);
}

/* sort_array (core/sort.h): the order qsort's rule asks for, any size, no allocation. */
static void test_sort(void)
{
    static int pairs[500][2];
    for (int n = 0; n <= 500; n += 7) {
        for (int i = 0; i < n; i++) {
            pairs[i][0] = (int)(hash_mix_u32((Uint32)(i * 31 + n)) % 50u);
            pairs[i][1] = i;
        }
        heapcount_frame_end();
        sort_array(pairs, (size_t)n, sizeof pairs[0], by_value_then_index);
        heapcount_frame_end();
        CHECK(heapcount_last_frame() == 0);
        for (int i = 1; i < n; i++) CHECK(by_value_then_index(pairs[i - 1], pairs[i]) < 0);
    }
    /* Elements bigger than the swap buffer (64 bytes) move whole. */
    typedef struct Big { int key; char fill[100]; int check; } Big;
    static Big big[40];
    for (int i = 0; i < 40; i++) big[i] = (Big){ .key = (i * 17) % 40, .check = (i * 17) % 40 * 3 };
    sort_array(big, 40, sizeof big[0], by_value_then_index);   /* compares 'key' then the first fill bytes (0) */
    for (int i = 0; i < 40; i++) CHECK(big[i].key == i && big[i].check == i * 3);
}

/* The kept transfer buffer's size (render/gpu_staging.h). */
static void test_staging_size(void)
{
    CHECK(gpu_staging_size_for(0, 100) == GPU_STAGING_MIN);
    CHECK(gpu_staging_size_for(GPU_STAGING_MIN, 100) == GPU_STAGING_MIN);         /* fits: kept */
    CHECK(gpu_staging_size_for(GPU_STAGING_MIN, 100000) == 128 * 1024);          /* grows to a power of two */
    CHECK(gpu_staging_size_for(0, GPU_STAGING_KEEP_MAX) == GPU_STAGING_KEEP_MAX);
    CHECK(gpu_staging_size_for(GPU_STAGING_KEEP_MAX, GPU_STAGING_KEEP_MAX + 1) == 0);   /* too big: its own */
    GpuStaging none = { 0 };
    SDL_GPUTransferBuffer *tb = (SDL_GPUTransferBuffer *)&none;
    CHECK(gpu_staging_begin(&none, 64, &tb) == NULL && tb == NULL);   /* no device: nothing */
    gpu_staging_release(&none);
}

/* The benchmark's memory line, and the soak's verdict (core/bench.h). */
static void test_bench_memory(void)
{
    static BenchStats s;
    for (int i = 0; i < 10; i++) {
        const BenchFrame f = { .frame_ms = 2.0, .gpu_created = i == 4 ? 3u : 0u, .heap_allocs = i < 5 ? 1u : 0u };
        bench_stats_add(&s, &f, 0, 0);
    }
    CHECK(s.gpu_created_sum == 3 && s.gpu_created_max == 3 && s.gpu_churn_frames == 1 && s.heap_allocs_sum == 5);
    GpuLedgerTotals t = { 0 };
    t.bytes = 3u * 1024u * 1024u;
    t.live[GPU_KIND_BUFFER] = 2;
    t.live[GPU_KIND_TEXTURE] = 5;
    t.peak_bytes = 4u * 1024u * 1024u;
    char line[320];
    bench_format_memory(&s, &t, line, sizeof line);
    CHECK(SDL_strstr(line, "gpu memory: 3.0 MB in 2 buffers / 5 textures") != NULL && SDL_strstr(line, "peak 4.0 MB") != NULL);
    CHECK(SDL_strstr(line, "created a frame: avg 0.30 max 3 (1 frames)") != NULL && SDL_strstr(line, "heap allocations a frame: avg 0.50 max 1") != NULL);

    /* Five samples, flat: STABLE. */
    BenchSoakSample x[6];
    for (int i = 0; i < 6; i++) {
        x[i] = (BenchSoakSample){ .seconds = 30.0 * (i + 1), .gpu_bytes = 100u << 20, .gpu_objects = 50, .frames = 1000,
                                  .rss_bytes = 200u << 20, .heap_live = 4000 };
    }
    char why[512];
    CHECK(bench_soak_verdict(x, 6, why, sizeof why) == BENCH_SOAK_STABLE);
    CHECK(SDL_strstr(why, "gpu +0.00 MB, +0 objects") != NULL);
    CHECK(bench_soak_verdict(x, 1, why, sizeof why) == BENCH_SOAK_TOO_SHORT);
    /* A spike in the RSS that comes back down is not growth (the least of the last third counts). */
    x[4].rss_bytes = 400u << 20;
    CHECK(bench_soak_verdict(x, 6, why, sizeof why) == BENCH_SOAK_STABLE);
    /* GPU bytes that keep growing: GROWING, said in words. */
    for (int i = 0; i < 6; i++) x[i].gpu_bytes = (100u + 2u * (Uint64)i) << 20;
    CHECK(bench_soak_verdict(x, 6, why, sizeof why) == BENCH_SOAK_GROWING);
    CHECK(SDL_strstr(why, "gpu +10.00 MB") != NULL && SDL_strstr(why, "(GROWING)") != NULL);
    CHECK(SDL_strcmp(bench_soak_verdict_name(BENCH_SOAK_GROWING), "GROWING") == 0);
    /* Flat again, but GPU objects made in every steady frame: CHURNING. The first interval does not count. */
    for (int i = 0; i < 6; i++) x[i].gpu_bytes = 100u << 20;
    x[0].churn_frames = 1000;
    CHECK(bench_soak_verdict(x, 6, why, sizeof why) == BENCH_SOAK_STABLE);
    for (int i = 1; i < 6; i++) x[i].churn_frames = x[i].gpu_created = 1000;
    CHECK(bench_soak_verdict(x, 6, why, sizeof why) == BENCH_SOAK_CHURNING);
    CHECK(SDL_strstr(why, "made in 5000 of 5000 steady frames") != NULL);
    bench_soak_format(&x[1], line, sizeof line);
    CHECK(SDL_strstr(line, "1:00 | gpu 100.0 MB in 50 objects, 1000 made | rss 200.0 MB") != NULL);
}

int main(void)
{
    heapcount_install();   /* as main.c does: before the tests allocate */
    printf("test_helpers\n");
    test_hashes();
    test_noise();
    test_easing();
    test_wrap();
    test_circles();
    test_hud_sizes();
    test_hud_bars();
    test_inventory_slots();
    test_backdrop_lights();
    test_snap();
    test_body_in_maze();
    test_bench_gpu();
    test_pacing_schedule();
    test_pacing_plan();
    test_pacing_settings();
    test_perf_summary();
    test_gpu_ledger();
    test_gpu_ledger_churn();
    test_heapcount();
    test_sort();
    test_staging_size();
    test_bench_memory();
    return test_finish();
}
