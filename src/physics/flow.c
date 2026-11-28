/* =============================================================================
 * physics/flow.c: finding the way through a tile map (see flow.h)
 * ============================================================================= */

#include "physics/flow.h"

#include <SDL3/SDL.h>

/* The four neighbours of a cell: right, left, down, up. */
static const int NEAR[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };

static bool open_cell(const Tilemap *m, int col, int row)
{
    return col >= 0 && row >= 0 && col < m->cols && row < m->rows && tilemap_get(m, col, row) != '#';
}

void flow_build(FlowField *f, const Tilemap *m, Vec2 target)
{
    /* The cells still to spread from, in the order they were reached: a
     * QUEUE (first in, first out), which is what makes the wave spread
     * evenly. Every cell goes in at most once, so the map's size is room
     * enough. 'static': 18 KB is a lot for the stack, and the game runs
     * its rules on one thread, so one shared copy is safe. */
    static unsigned short queue[TILEMAP_ROWS_MAX * TILEMAP_COLS_MAX][2];
    for (int row = 0; row < TILEMAP_ROWS_MAX; row++) {
        for (int col = 0; col < TILEMAP_COLS_MAX; col++) f->steps[row][col] = FLOW_UNREACHABLE;
    }
    f->valid = tilemap_cell_at(m, target, &f->target_col, &f->target_row) && open_cell(m, f->target_col, f->target_row);
    if (!f->valid) return;

    int head = 0, tail = 0;   /* queue[head..tail-1] is what is waiting */
    f->steps[f->target_row][f->target_col] = 0;
    queue[tail][0] = (unsigned short)f->target_col;
    queue[tail++][1] = (unsigned short)f->target_row;
    while (head < tail) {
        const int col = queue[head][0], row = queue[head][1];
        head++;
        const int next = f->steps[row][col] + 1;
        for (int n = 0; n < 4; n++) {
            const int c = col + NEAR[n][0], r = row + NEAR[n][1];
            if (!open_cell(m, c, r) || f->steps[r][c] != FLOW_UNREACHABLE) continue;   /* a wall, or reached already (by a way at least as short) */
            f->steps[r][c] = (unsigned short)next;
            queue[tail][0] = (unsigned short)c;
            queue[tail++][1] = (unsigned short)r;
        }
    }
}

int flow_steps(const FlowField *f, const Tilemap *m, Vec2 from)
{
    int col, row;
    if (!f->valid || !tilemap_cell_at(m, from, &col, &row)) return FLOW_UNREACHABLE;
    return f->steps[row][col];
}

Vec2 flow_direction(const FlowField *f, const Tilemap *m, Vec2 from)
{
    int col, row;
    if (!f->valid || !tilemap_cell_at(m, from, &col, &row)) return vec2(0.0f, 0.0f);
    const int here = f->steps[row][col];
    if (here == 0 || here == FLOW_UNREACHABLE) return vec2(0.0f, 0.0f);
    /* The neighbour with the fewest steps left. */
    int best = here, best_col = col, best_row = row;
    for (int n = 0; n < 4; n++) {
        const int c = col + NEAR[n][0], r = row + NEAR[n][1];
        if (!open_cell(m, c, r) || f->steps[r][c] >= best) continue;
        best = f->steps[r][c];
        best_col = c;
        best_row = r;
    }
    /* Towards that cell's MIDDLE (not just "left" or "up"): a thing that is
     * off-centre is drawn back to the middle of the corridor as it goes. */
    const Vec2 to = vec2_sub(tilemap_cell_center(m, best_col, best_row), from);
    const float far = vec2_length(to);
    return far > 0.001f ? vec2_scale(to, 1.0f / far) : vec2(0.0f, 0.0f);
}
