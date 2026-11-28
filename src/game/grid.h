/* =============================================================================
 * game/grid.h: the play field as a grid of square cells
 *
 * Neon Thicket's rules are CELL-BASED: a crystal sits in one cell, a Coil
 * moves from cell to cell, the Pruner's root zone is the bottom rows. The
 * grid fills the whole 1920 x 1080 logical screen (DESIGN.md 4: a full-width
 * field): 48 columns x 27 rows of 40 units. In 4K each cell is 80 pixels.
 *
 * Cell (col, row) has its top-left corner at (col * GRID_CELL, row * GRID_CELL),
 * with row 0 at the top (+y is down, like the rest of the game).
 *
 * The Grid struct is plain data embedded in the World: no pointers, nothing
 * to free. A cell is empty or holds a CRYSTAL with some hit points left.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>   /* Uint8 */
#include "core/math.h"
#include "render/renderer.h"

/* Structural numbers (they size arrays), so #defines, not tuning values.
 * GRID_COLS * GRID_CELL == GAME_WIDTH and GRID_ROWS * GRID_CELL == GAME_HEIGHT:
 * grid.c checks that at compile time. */
enum { GRID_COLS = 48, GRID_ROWS = 27 };
#define GRID_CELL 40.0f

/* What a cell holds. */
typedef enum CellKind {
    CELL_EMPTY,
    /* Everything below is a crystal: it blocks shots, Coils and the Pruner
     * and takes tune.crystal_hp hits. The kinds differ in what ELSE they do. */
    CELL_CRYSTAL,    /* plain */
    CELL_LUMEN,      /* glows; each one still standing when a wave is cleared is HARVESTED for points */
    CELL_BLOOM,      /* bursts when destroyed: damages the crystals around it and destroys nearby Coil segments */
    CELL_MIRROR,     /* the Pruner's shot REFLECTS off it diagonally (world_shots.c); only blooms and the lance break it */
    CELL_THORN,      /* armoured (tune.thorn_hp hits), never regrows, and leaves its square BARREN when it breaks */
    CELL_KIND_COUNT
} CellKind;

typedef struct Grid {
    /* A 2D array: GRID_ROWS rows of GRID_COLS bytes, stored row after row
     * in one block. cells[row][col]: the row comes FIRST, because that's
     * how C lays the rows out in memory (row-major order). */
    Uint8 cells[GRID_ROWS][GRID_COLS];   /* a CellKind per cell (a byte is plenty) */
    Uint8 hp[GRID_ROWS][GRID_COLS];      /* hits a crystal can still take (0 for an empty cell) */
    Uint8 flash[GRID_ROWS][GRID_COLS];   /* ticks left of the "just hit" flash (drawing only) */
    Uint16 regrow[GRID_ROWS][GRID_COLS]; /* ticks a damaged crystal has been left alone (it regrows a hit point in time) */
    bool  dimmed[GRID_ROWS][GRID_COLS];  /* a lumen a Coil touched this wave: it pays nothing at this wave's harvest */
    bool  blight[GRID_ROWS][GRID_COLS];  /* a BLIGHTED crystal (world_blight.c): spreads, never regrows, frenzies Coils, pays no harvest */
    bool  thread[GRID_ROWS][GRID_COLS];  /* an empty cell crossed by a Weaver's thread (world_weaver.c): blocks shots and Coils */
    bool  barren[GRID_ROWS][GRID_COLS];  /* a thorn broke here: nothing grows on this square until the next grove */
} Grid;

/* Every cell empty. */
void grid_clear(Grid *g);

/* True if (col, row) is inside the field. */
bool grid_in_bounds(int col, int row);

/* The centre of cell (col, row) in game units. */
Vec2 grid_cell_center(int col, int row);

/* Which cell the point p is in, written to *col and *row. False (and
 * nothing written) if p is outside the field. */
bool grid_cell_at(Vec2 p, int *col, int *row);

/* The first row of the root zone (the Pruner's area at the bottom):
 * rows root_row..GRID_ROWS-1. From tune.root_zone_rows. */
int  grid_root_row(void);

/* True if 'row' is inside the root zone. */
bool grid_in_root_zone(int row);

/* Puts a fresh plain crystal in the cell (does nothing outside the field). */
void grid_set_crystal(Grid *g, int col, int row);

/* The same for any kind of crystal, with that kind's full hit points
 * (grid_full_hp). Does nothing on a BARREN square: nothing grows there. */
void grid_set(Grid *g, int col, int row, CellKind kind);

/* The hit points a fresh crystal of 'kind' has: tune.thorn_hp for a thorn,
 * tune.mirror_hp for a mirror, tune.crystal_hp for the others. One helper,
 * so the rules and the drawing (how dim is a damaged one?) can't disagree. */
int  grid_full_hp(CellKind kind);

/* A new grove: the barren squares may grow again. */
void grid_clear_barren(Grid *g);

/* True if (col, row) is on the field and holds a crystal of any kind. */
bool grid_has_crystal(const Grid *g, int col, int row);

/* How many cells of exactly 'kind' the field holds. */
int  grid_count_kind(const Grid *g, CellKind kind);

/* Lumen crystals still bright (not dimmed, not blighted): the ones the harvest pays for. */
int  grid_count_bright_lumens(const Grid *g);

/* A new wave: every lumen shines again. */
void grid_clear_dimmed(Grid *g);

/* True if nothing can move into (col, row): a crystal, a thread, or outside the field. */
bool grid_blocked(const Grid *g, int col, int row);

/* One hit on the crystal in (col, row). Returns true if that destroyed it
 * (the cell is then empty). An empty cell: false, nothing happens. */
bool grid_damage(Grid *g, int col, int row);

/* How many crystals (of any kind) stand in rows row_from..row_to (inclusive). */
int  grid_count_crystals(const Grid *g, int row_from, int row_to);

/* Once per tick: runs down the hit flashes, and lets damaged crystals
 * regrow (the living thicket: one hit point back for every
 * tune.crystal_regrow_seconds a crystal is left alone; 0 = never). */
void grid_update(Grid *g);
/* The same with regrowth 'regrow_rate' times as fast (the OVERGROWTH modifier: 2). */
void grid_update_rate(Grid *g, float regrow_rate);

/* Draws the faint lattice and the root zone's glow (not the crystals:
 * world_draw.c draws those, as sprites or vectors). 'time' (seconds) makes
 * the root line's vine sway and breathe; 'dim' (0..1) fades the whole thing
 * (the wave intro); 'alarm' (0..1) lights the vine up while a Coil is in the
 * root zone. 'lattice' and 'root' are the wave's palette colours. */
void grid_draw(const Grid *g, Renderer *r, float time, float dim, float alarm, Color lattice, Color root);
