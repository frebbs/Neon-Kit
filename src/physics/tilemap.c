/* =============================================================================
 * physics/tilemap.c: rooms made of square cells (see tilemap.h)
 * ============================================================================= */

#include "physics/tilemap.h"

#include <SDL3/SDL.h>
#include "render/neon.h"

static const char WALL = '#';

bool tilemap_from_text(Tilemap *m, const char *const *rows, int row_count, float cell, Vec2 origin)
{
    SDL_memset(m, 0, sizeof *m);   /* 'sizeof *m': the size of the Tilemap it points at, not of the pointer */
    m->cell = cell;
    m->origin = origin;
    if (row_count <= 0 || row_count > TILEMAP_ROWS_MAX) return false;
    const size_t cols = SDL_strlen(rows[0]);
    if (cols == 0 || cols > TILEMAP_COLS_MAX) return false;
    for (int r = 0; r < row_count; r++) {
        if (SDL_strlen(rows[r]) != cols) return false;
        /* Copies the row's characters WITHOUT the '\0' that ends the string:
         * the map knows its width, so it doesn't need one. */
        SDL_memcpy(m->cells[r], rows[r], cols);
    }
    m->cols = (int)cols;
    m->rows = row_count;
    return true;
}

/* True if cell (col, row) is a wall; outside the map everything is. */
static bool solid_cell(const Tilemap *m, int col, int row)
{
    if (col < 0 || row < 0 || col >= m->cols || row >= m->rows) return true;
    return m->cells[row][col] == WALL;
}

bool tilemap_solid_at(const Tilemap *m, Vec2 p)
{
    /* SDL_floorf, not a plain cast: a cast rounds towards zero, so -0.5
     * would land in cell 0 instead of outside the map. */
    return solid_cell(m, (int)SDL_floorf((p.x - m->origin.x) / m->cell), (int)SDL_floorf((p.y - m->origin.y) / m->cell));
}

bool tilemap_box_blocked(const Tilemap *m, Vec2 center, float half)
{
    /* Every cell the square overlaps, from its top-left to its bottom-right.
     * (The tiny 0.001 keeps a square that only TOUCHES a wall's edge free.) */
    const int c0 = (int)SDL_floorf((center.x - half - m->origin.x) / m->cell);
    const int c1 = (int)SDL_floorf((center.x + half - 0.001f - m->origin.x) / m->cell);
    const int r0 = (int)SDL_floorf((center.y - half - m->origin.y) / m->cell);
    const int r1 = (int)SDL_floorf((center.y + half - 0.001f - m->origin.y) / m->cell);
    for (int row = r0; row <= r1; row++) {
        for (int col = c0; col <= c1; col++) {
            if (solid_cell(m, col, row)) return true;
        }
    }
    return false;
}

Vec2 tilemap_move(const Tilemap *m, Vec2 pos, float half, Vec2 delta)
{
    /* One axis at a time: if the sideways part of the move ends in a wall
     * it is dropped, and the up-and-down part is still tried. That is what
     * makes a thing slide along a wall. */
    /* A blocked move is tried again at half the length, a few times: so the
     * thing ends close against the wall instead of a whole step short of it. */
    for (int axis = 0; axis < 2; axis++) {
        Vec2 step = axis == 0 ? vec2(delta.x, 0.0f) : vec2(0.0f, delta.y);
        for (int tries = 0; tries < 5; tries++) {
            const Vec2 to = vec2_add(pos, step);
            if (!tilemap_box_blocked(m, to, half)) {
                pos = to;
                break;
            }
            step = vec2_scale(step, 0.5f);
        }
    }
    return pos;
}

bool tilemap_path_blocked(const Tilemap *m, Vec2 a, Vec2 b)
{
    /* Look at points along the path, a quarter of a cell apart: close
     * enough that no wall (a whole cell thick) can be stepped over. */
    const float length = vec2_length(vec2_sub(b, a));
    const int steps = (int)(length / (m->cell * 0.25f)) + 1;
    for (int i = 0; i <= steps; i++) {
        if (tilemap_solid_at(m, vec2_lerp(a, b, (float)i / (float)steps))) return true;
    }
    return false;
}

Vec2 tilemap_cell_center(const Tilemap *m, int col, int row)
{
    return vec2(m->origin.x + ((float)col + 0.5f) * m->cell, m->origin.y + ((float)row + 0.5f) * m->cell);
}

bool tilemap_find(const Tilemap *m, char mark, Vec2 *out)
{
    for (int row = 0; row < m->rows; row++) {
        for (int col = 0; col < m->cols; col++) {
            if (m->cells[row][col] != mark) continue;
            *out = tilemap_cell_center(m, col, row);   /* '*out': write into the caller's variable */
            return true;
        }
    }
    return false;
}

void tilemap_draw(const Tilemap *m, Renderer *r, Color line, Color fill, float line_width)
{
    const float s = m->cell;
    for (int row = 0; row < m->rows; row++) {
        for (int col = 0; col < m->cols; col++) {
            if (!solid_cell(m, col, row)) continue;
            const Vec2 c = tilemap_cell_center(m, col, row);
            const float x0 = c.x - s * 0.5f, x1 = c.x + s * 0.5f, y0 = c.y - s * 0.5f, y1 = c.y + s * 0.5f;
            renderer_rect(r, c, s, s, fill);
            /* A line only where the wall meets floor: neighbouring wall
             * cells join into one shape with one outline. */
            if (!solid_cell(m, col, row - 1)) neon_line(r, vec2(x0, y0), vec2(x1, y0), line_width, line);
            if (!solid_cell(m, col, row + 1)) neon_line(r, vec2(x0, y1), vec2(x1, y1), line_width, line);
            if (!solid_cell(m, col - 1, row)) neon_line(r, vec2(x0, y0), vec2(x0, y1), line_width, line);
            if (!solid_cell(m, col + 1, row)) neon_line(r, vec2(x1, y0), vec2(x1, y1), line_width, line);
        }
    }
}
