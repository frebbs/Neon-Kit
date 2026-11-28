/* =============================================================================
 * tests/test_grid.c: the cell grid (cells, bounds, the root zone)
 * ============================================================================= */

#include "test_common.h"
#include "game/grid.h"
#include "game/tuning.h"

static void test_fills_the_screen(void)
{
    CHECK((float)GRID_COLS * GRID_CELL == (float)GAME_WIDTH);
    CHECK((float)GRID_ROWS * GRID_CELL == (float)GAME_HEIGHT);
}

static void test_cell_lookup(void)
{
    int col = -1, row = -1;
    CHECK(grid_cell_at(vec2(0.0f, 0.0f), &col, &row) && col == 0 && row == 0);
    CHECK(grid_cell_at(vec2(1919.9f, 1079.9f), &col, &row) && col == GRID_COLS - 1 && row == GRID_ROWS - 1);
    /* Every cell's centre is in that cell. */
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            int cc, rr;
            CHECK(grid_cell_at(grid_cell_center(c, r), &cc, &rr) && cc == c && rr == r);
        }
    }
    /* Outside the field: no cell, and *col / *row are left alone. A small
     * negative must not round to cell 0 (a cast would round towards zero). */
    col = 77;
    CHECK(!grid_cell_at(vec2(-0.5f, 10.0f), &col, &row) && col == 77);
    CHECK(!grid_cell_at(vec2(10.0f, (float)GAME_HEIGHT), &col, &row));
    CHECK(!grid_in_bounds(GRID_COLS, 0) && !grid_in_bounds(0, -1) && grid_in_bounds(0, 0));
}

static void test_root_zone(void)
{
    int root = grid_root_row();
    CHECK(root == GRID_ROWS - tune.root_zone_rows);
    CHECK(grid_in_root_zone(GRID_ROWS - 1));
    CHECK(grid_in_root_zone(root));
    CHECK(!grid_in_root_zone(root - 1));
    CHECK(!grid_in_root_zone(GRID_ROWS));
}

static void test_clear(void)
{
    Grid g;
    SDL_memset(&g, 0xAB, sizeof g);   /* garbage */
    grid_clear(&g);
    bool all_empty = true;
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) all_empty = all_empty && g.cells[r][c] == CELL_EMPTY;
    }
    CHECK(all_empty);
}

static void test_crystals(void)
{
    Grid g;
    grid_clear(&g);
    grid_set_crystal(&g, 5, 7);
    grid_set_crystal(&g, -1, 7);                       /* outside: ignored */
    CHECK(g.cells[7][5] == CELL_CRYSTAL && g.hp[7][5] == tune.crystal_hp);
    CHECK(grid_blocked(&g, 5, 7) && !grid_blocked(&g, 6, 7));
    CHECK(grid_blocked(&g, -1, 7) && grid_blocked(&g, 0, GRID_ROWS));   /* off the field counts as blocked */
    CHECK(grid_count_crystals(&g, 0, GRID_ROWS - 1) == 1 && grid_count_crystals(&g, 8, 20) == 0);
    /* It takes crystal_hp hits; only the last one destroys it. */
    for (int i = 1; i < tune.crystal_hp; i++) CHECK(!grid_damage(&g, 5, 7));
    CHECK(g.hp[7][5] == 1 && g.flash[7][5] > 0);
    CHECK(grid_damage(&g, 5, 7));
    CHECK(g.cells[7][5] == CELL_EMPTY && !grid_blocked(&g, 5, 7));
    CHECK(!grid_damage(&g, 5, 7));                     /* nothing there now */
}

/* The living thicket: a damaged crystal left alone regrows, one hit point
 * per crystal_regrow_seconds, up to full; a new hit starts the wait again. */
static void test_regrowth(void)
{
    Grid g;
    grid_clear(&g);
    grid_set_crystal(&g, 3, 3);
    grid_damage(&g, 3, 3);
    grid_damage(&g, 3, 3);
    CHECK(g.hp[3][3] == tune.crystal_hp - 2);
    const int ticks = (int)(tune.crystal_regrow_seconds * (float)GAME_TICK_RATE);
    for (int t = 0; t < ticks - 1; t++) grid_update(&g);
    CHECK(g.hp[3][3] == tune.crystal_hp - 2);          /* not yet */
    grid_update(&g);
    CHECK(g.hp[3][3] == tune.crystal_hp - 1);
    for (int t = 0; t < ticks / 2; t++) grid_update(&g);
    grid_damage(&g, 3, 3);                             /* hit while regrowing: the wait starts over */
    for (int t = 0; t < ticks - 1; t++) grid_update(&g);
    CHECK(g.hp[3][3] == tune.crystal_hp - 2);
    for (int t = 0; t < ticks * 5; t++) grid_update(&g);
    CHECK(g.hp[3][3] == tune.crystal_hp);              /* full, and it stops there */
    CHECK(g.cells[4][4] == CELL_EMPTY);                /* empty cells never grow anything */
}

int main(void)
{
    test_crystals();
    test_regrowth();
    test_fills_the_screen();
    test_cell_lookup();
    test_root_zone();
    test_clear();
    return test_finish();
}
