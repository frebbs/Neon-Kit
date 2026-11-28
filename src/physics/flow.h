/* =============================================================================
 * physics/flow.h: finding the way through a tile map
 *
 * "How does this get to that, round the walls?" A FlowField answers it for
 * EVERY cell of a Tilemap at once: for one target (the hero, a clicked
 * spot, a gate) it holds how many steps each open cell is from it, going
 * only through open cells. A thing anywhere on the map then just steps to
 * whichever neighbouring cell is nearer: no path is stored, and a hundred
 * things can follow the same field.
 *
 * It is built by a "breadth-first search": start at the target (0 steps),
 * give its open neighbours 1, their neighbours 2, and so on outwards like a
 * wave, until every reachable cell has its number. Building it looks at each
 * cell once, so it is cheap; build it again when the target changes cell.
 *
 * Memory: one fixed array of numbers (two bytes a cell): a FlowField is
 * 18 KB. Embed it in the World beside the Tilemap it is for, or make it
 * 'static': never a local variable of a function (the stack is small).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "physics/tilemap.h"

/* A cell that cannot be reached from the target (a wall, or walled off). */
enum { FLOW_UNREACHABLE = 0xFFFF };

typedef struct FlowField {
    unsigned short steps[TILEMAP_ROWS_MAX][TILEMAP_COLS_MAX];   /* steps[row][col]: cells to walk from there to the target ('unsigned short': 0..65535 in two bytes) */
    int  target_col, target_row;
    bool valid;                    /* false until built, or if the target was not on open floor */
} FlowField;

/* Checked when this is compiled: if the map's biggest size is ever raised,
 * the build stops here until the "18 KB" above and in CHANGELOG.md is put right. */
_Static_assert(sizeof(FlowField) <= 20 * 1024, "FlowField grew: update the size its documentation gives");

/* Builds the field for getting to 'target' (a point on the map) over 'm'.
 * Moves are up, down, left and right (not across corners, so nothing is
 * sent through the gap between two diagonal walls). */
void flow_build(FlowField *f, const Tilemap *m, Vec2 target);

/* How many cells a thing at 'from' must walk to reach the target, or
 * FLOW_UNREACHABLE. */
int flow_steps(const FlowField *f, const Tilemap *m, Vec2 from);

/* The way to go from 'from': a direction of length 1 towards the middle of
 * the neighbouring cell that is one step nearer the target. (0, 0) when
 * 'from' is already in the target's cell, or cannot reach it. */
Vec2 flow_direction(const FlowField *f, const Tilemap *m, Vec2 from);
