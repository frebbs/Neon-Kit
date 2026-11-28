/* =============================================================================
 * physics/tilemap.h: rooms made of square cells, seen from above
 *
 * For top-down games. A Tilemap is a grid of cells, each either SOLID (a
 * wall) or open floor. Things move over the floor and are stopped by the
 * walls; a thing that walks into a wall at a slant SLIDES along it instead
 * of sticking, because each move is tried one axis at a time.
 *
 * A room is written as text, one string per row, so a level can be read
 * (and edited) at a glance:
 *
 *     "########"
 *     "#..##..#"      '#' is a wall; anything else is floor (a game may use
 *     "#......#"      other letters for its own marks: 'P' where the player
 *     "########"      starts, say: tilemap_find finds them)
 *
 * Everything here is a pure function of its arguments: no globals, no
 * tuning file, no randomness. Outside the map counts as solid, so nothing
 * ever leaves it.
 *
 * Memory: one fixed array inside the struct. Embed a Tilemap in the game's
 * World; nothing to allocate or free. The row strings given to
 * tilemap_from_text are only read while it runs.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/math.h"
#include "render/renderer.h"

/* The biggest map: 128 x 72 cells. At 60 units a cell that is 7680 x 4320:
 * four screens each way (a game scrolls over it with a camera,
 * render/camera.h). A map may be any size up to that. */
enum { TILEMAP_COLS_MAX = 128, TILEMAP_ROWS_MAX = 72 };

typedef struct Tilemap {
    int   cols, rows;      /* cells across and down */
    float cell;            /* the side of one cell, units */
    Vec2  origin;          /* where the top-left corner of cell (0, 0) is on the screen */
    char  cells[TILEMAP_ROWS_MAX][TILEMAP_COLS_MAX];   /* cells[row][col]: the character the text had there */
} Tilemap;

/* Builds the map from 'row_count' strings (all the same length). Returns
 * false, with an empty map, if there are too many rows or columns or the
 * rows differ in length. */
bool tilemap_from_text(Tilemap *m, const char *const *rows, int row_count, float cell, Vec2 origin);

/* A map of 'cols' x 'rows' cells, every one holding 'fill' ('#': solid rock
 * to carve rooms out of; '.': an open field). Sizes are cut to the maximum. */
void tilemap_blank(Tilemap *m, int cols, int rows, float cell, Vec2 origin, char fill);

/* The character in cell (col, row); '#' outside the map. */
char tilemap_get(const Tilemap *m, int col, int row);

/* Changes cell (col, row): how a game alters its world (a door opened, a
 * wall dug through, a chest taken). Nothing happens outside the map. */
void tilemap_set(Tilemap *m, int col, int row, char what);

/* Which cell point 'p' is in, into '*col' and '*row'. False (and nothing
 * written) if it is outside the map. */
bool tilemap_cell_at(const Tilemap *m, Vec2 p, int *col, int *row);

/* True if the cell under point 'p' is a wall (or 'p' is outside the map). */
bool tilemap_solid_at(const Tilemap *m, Vec2 p);

/* True if a square of half-size 'half' centred on 'center' touches a wall. */
bool tilemap_box_blocked(const Tilemap *m, Vec2 center, float half);

/* Moves a square thing of half-size 'half' from 'pos' by 'delta' and returns
 * where it ends up: each axis is tried on its own, so a wall stops the move
 * across it and leaves the move along it. Keep one move shorter than a cell
 * (speed x dt < cell), or it could step over a wall. */
Vec2 tilemap_move(const Tilemap *m, Vec2 pos, float half, Vec2 delta);

/* True if the straight path a-b crosses a wall (a shot's path of one tick,
 * or "can this see that"). */
bool tilemap_path_blocked(const Tilemap *m, Vec2 a, Vec2 b);

/* The middle of cell (col, row), on the screen. */
Vec2 tilemap_cell_center(const Tilemap *m, int col, int row);

/* Finds the first cell holding character 'mark', row by row; true and its
 * middle in '*out' if there is one. */
bool tilemap_find(const Tilemap *m, char mark, Vec2 *out);

/* Draws the walls as vectors: each wall cell filled, with a neon line on
 * every side that faces floor. (A game with wall art draws its own sprites
 * over the same cells.) */
void tilemap_draw(const Tilemap *m, Renderer *r, Color line, Color fill, float line_width);

/* The same, but only the cells between world points 'view_min' and
 * 'view_max' (a camera's view: camera_view): a big map costs no more to draw
 * than what is on screen. */
void tilemap_draw_view(const Tilemap *m, Renderer *r, Color line, Color fill, float line_width, Vec2 view_min, Vec2 view_max);
