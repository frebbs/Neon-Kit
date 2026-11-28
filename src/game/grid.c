/* =============================================================================
 * game/grid.c: the cell grid (see grid.h)
 * ============================================================================= */

#include "game/grid.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "render/neon.h"
#include "game/tuning.h"

/* A "static assertion" is checked by the COMPILER, not at run time: if the
 * grid ever stops matching the screen, the build fails right here. (The
 * cell size is a float, so the check multiplies by the integer 40.) */
SDL_COMPILE_TIME_ASSERT(grid_width,  GRID_COLS * 40 == GAME_WIDTH);
SDL_COMPILE_TIME_ASSERT(grid_height, GRID_ROWS * 40 == GAME_HEIGHT);

/* The lattice and root zone colours: Glasswood's cyan, art direction rather
 * than tuning (TD-038's rule: colours stay in code). */
static const Color ROOT_ALARM_COLOR = { 1.0f, 0.25f, 0.4f, 1.0f };   /* a Coil is in the root zone */

/* Part way from colour a (t = 0) to colour b (t = 1). */
static Color color_lerp(Color a, Color b, float t)
{
    return (Color){ a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t };
}

void grid_clear(Grid *g)
{
    /* sizeof *g is the whole struct (every 48 x 27 array in it), not a
     * pointer: CELL_EMPTY is 0, so zeroing everything empties every cell. */
    SDL_memset(g, 0, sizeof *g);
}

void grid_set_crystal(Grid *g, int col, int row)
{
    grid_set(g, col, row, CELL_CRYSTAL);
}

bool grid_has_crystal(const Grid *g, int col, int row)
{
    return grid_in_bounds(col, row) && g->cells[row][col] != CELL_EMPTY;
}

int grid_count_kind(const Grid *g, CellKind kind)
{
    int n = 0;
    for (int row = 0; row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) n += g->cells[row][col] == kind;
    }
    return n;
}

void grid_set(Grid *g, int col, int row, CellKind kind)
{
    if (!grid_in_bounds(col, row) || kind <= CELL_EMPTY || kind >= CELL_KIND_COUNT) return;
    if (g->barren[row][col]) return;   /* a thorn broke here: nothing grows on its square */
    g->cells[row][col] = (Uint8)kind;
    g->hp[row][col]    = (Uint8)grid_full_hp(kind);
    g->flash[row][col] = 0;
    g->regrow[row][col] = 0;
    g->dimmed[row][col] = false;
    g->blight[row][col] = false;
}

int grid_full_hp(CellKind kind)
{
    int hp = kind == CELL_THORN ? tune.thorn_hp : kind == CELL_MIRROR ? tune.mirror_hp : tune.crystal_hp;
    return SDL_clamp(hp, 1, 255);   /* it is stored in a byte */
}

void grid_clear_barren(Grid *g)
{
    SDL_memset(g->barren, 0, sizeof g->barren);
}

bool grid_blocked(const Grid *g, int col, int row)
{
    return !grid_in_bounds(col, row) || g->cells[row][col] != CELL_EMPTY || g->thread[row][col];
}

bool grid_damage(Grid *g, int col, int row)
{
    if (!grid_has_crystal(g, col, row)) return false;
    g->flash[row][col] = (Uint8)SDL_clamp(tune.crystal_flash_ticks, 0, 255);
    g->regrow[row][col] = 0;   /* hit again: its regrowth starts over */
    if (g->hp[row][col] > 1) {
        g->hp[row][col]--;
        return false;
    }
    if (g->cells[row][col] == CELL_THORN) g->barren[row][col] = true;   /* nothing grows where a thorn stood */
    g->cells[row][col] = CELL_EMPTY;
    g->hp[row][col]    = 0;
    g->dimmed[row][col] = false;
    g->blight[row][col] = false;   /* the blight goes with the crystal */
    return true;
}

int grid_count_bright_lumens(const Grid *g)
{
    int n = 0;
    for (int row = 0; row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) n += g->cells[row][col] == CELL_LUMEN && !g->dimmed[row][col] && !g->blight[row][col];
    }
    return n;
}

void grid_clear_dimmed(Grid *g)
{
    SDL_memset(g->dimmed, 0, sizeof g->dimmed);   /* sizeof an ARRAY member: all of it */
}

int grid_count_crystals(const Grid *g, int row_from, int row_to)
{
    int n = 0;
    for (int row = SDL_max(row_from, 0); row <= SDL_min(row_to, GRID_ROWS - 1); row++) {
        for (int col = 0; col < GRID_COLS; col++) n += g->cells[row][col] != CELL_EMPTY;
    }
    return n;
}

void grid_update(Grid *g)
{
    grid_update_rate(g, 1.0f);
}

void grid_update_rate(Grid *g, float regrow_rate)
{
    /* Seconds -> ticks, capped to what the Uint16 counter can hold (~18 min).
     * A higher rate is a shorter wait (2 = half the ticks). */
    const int regrow_ticks = (int)SDL_min(tune.crystal_regrow_seconds * (float)GAME_TICK_RATE / SDL_max(regrow_rate, 0.01f), 65000.0f);
    for (int row = 0; row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) {
            if (g->flash[row][col] > 0) g->flash[row][col]--;
            /* A damaged crystal left alone grows back, one hit point at a time. */
            const CellKind kind = (CellKind)g->cells[row][col];
            if (kind == CELL_EMPTY || kind == CELL_THORN || regrow_ticks <= 0) continue;   /* a thorn never heals */
            if (g->hp[row][col] >= grid_full_hp(kind)) continue;
            if (g->blight[row][col]) continue;   /* a blighted crystal never heals by itself */
            if (++g->regrow[row][col] >= regrow_ticks) {
                g->regrow[row][col] = 0;
                g->hp[row][col]++;
            }
        }
    }
}

bool grid_in_bounds(int col, int row)
{
    return col >= 0 && col < GRID_COLS && row >= 0 && row < GRID_ROWS;
}

Vec2 grid_cell_center(int col, int row)
{
    return vec2(((float)col + 0.5f) * GRID_CELL, ((float)row + 0.5f) * GRID_CELL);
}

bool grid_cell_at(Vec2 p, int *col, int *row)
{
    /* SDL_floorf, not a plain (int) cast: a cast rounds TOWARDS ZERO, so
     * -0.5 would become cell 0 instead of -1 (outside). */
    int c = (int)SDL_floorf(p.x / GRID_CELL);
    int r = (int)SDL_floorf(p.y / GRID_CELL);
    if (!grid_in_bounds(c, r)) return false;
    *col = c;
    *row = r;
    return true;
}

int grid_root_row(void)
{
    return GRID_ROWS - SDL_clamp(tune.root_zone_rows, 1, GRID_ROWS - 1);
}

bool grid_in_root_zone(int row)
{
    return row >= grid_root_row() && row < GRID_ROWS;
}

void grid_draw(const Grid *g, Renderer *r, float time, float dim, float alarm, Color lattice_color, Color root_color)
{
    (void)g;   /* the crystals are drawn by world_draw.c (sprites or vectors) */
    const float w = (float)GAME_WIDTH, h = (float)GAME_HEIGHT;

    /* The lattice: one faint line per cell edge. Plain lines (not neon):
     * they should sit far behind everything, barely there. */
    Color lattice = color_with_alpha(lattice_color, tune.grid_line_alpha * dim);
    for (int c = 1; c < GRID_COLS; c++) {
        float x = (float)c * GRID_CELL;
        renderer_line(r, vec2(x, 0.0f), vec2(x, h), tune.grid_line_width, lattice);
    }
    for (int row = 1; row < GRID_ROWS; row++) {
        float y = (float)row * GRID_CELL;
        renderer_line(r, vec2(0.0f, y), vec2(w, y), tune.grid_line_width, lattice);
    }

    /* The root zone: a soft wash over its rows and a glowing boundary line
     * that breathes slowly, so the player always sees where they can go. */
    float top = (float)grid_root_row() * GRID_CELL;
    float zone_h = h - top;
    renderer_rect(r, vec2(w * 0.5f, top + zone_h * 0.5f), w, zone_h,
                  color_with_alpha(root_color, tune.root_zone_fill_alpha * dim));
    float breathe = tune.root_line_glow_base + tune.root_line_glow_amp * SDL_sinf(time * tune.root_line_glow_speed);
    breathe *= 1.0f + alarm * tune.root_alarm_bright;
    neon_line(r, vec2(0.0f, top), vec2(w, top), tune.root_line_width * 0.5f, color_scale(root_color, breathe * dim * 0.5f));
    /* The VINE: a wavy line along the boundary, made of short straight
     * pieces. Two slow waves added together look less regular than one. It
     * sways faster and turns hot pink while a Coil is in the root zone. */
    enum { VINE_PIECES = 96 };
    Color vine = color_lerp(root_color, ROOT_ALARM_COLOR, alarm);
    float sway = time * (1.0f + alarm * tune.root_alarm_sway);
    Vec2 last = vec2(0.0f, top);
    for (int i = 1; i <= VINE_PIECES; i++) {
        float x = w * (float)i / (float)VINE_PIECES;
        float y = top + tune.root_vine_amp * (SDL_sinf(x * 0.011f + sway * 1.3f) * 0.7f + SDL_sinf(x * 0.027f - sway * 0.8f) * 0.3f);
        Vec2 next = vec2(x, y);
        neon_line(r, last, next, tune.root_line_width, color_scale(vine, breathe * dim));
        last = next;
    }
}
