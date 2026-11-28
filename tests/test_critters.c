/* =============================================================================
 * tests/test_critters.c: the Sower and its seeds, the Blight Wisp and blight,
 * the Weaver and its threads (game/critters.c, world_sower.c,
 * world_blight.c, world_weaver.c)
 * ============================================================================= */

#include "test_common.h"
#include "game/tuning.h"
#include "game/world_internal.h"

static World w;
static Input in;

/* Playing on 'wave' with the Coils held still, the field empty and no
 * creature coming by itself, so each test places exactly what it needs. */
static void playing_on(Uint64 seed, int wave)
{
    start_game(&w, seed, DIFFICULTY_NORMAL);
    SDL_memset(&in, 0, sizeof in);
    while (w.wave < wave) world_cheat_skip_wave(&w);
    for (int t = 0; t < 600 && w.phase != PHASE_PLAYING; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    w.coils.steps_per_second = 0.0f;
    w.moth_timer = w.sower_timer = w.wisp_timer = w.weaver_timer = 1.0e6f;
    w.blight_timer = 1.0e6f;
    grid_clear(&w.grid);
}

static void run(int ticks)
{
    for (int t = 0; t < ticks; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
}

static int seeds_active(void)
{
    int n = 0;
    for (int i = 0; i < SEED_MAX; i++) n += w.critters.seeds[i].active;
    return n;
}

static int blighted(void)
{
    int n = 0;
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) n += w.grid.blight[r][c];
    }
    return n;
}

/* None before their first wave; from it, they come by themselves. */
static void test_when_they_come(void)
{
    playing_on(90, 1);
    w.sower_timer = 0.0f;
    run(60 * 5);
    CHECK(sower_count(&w.critters) == 0);
    playing_on(90, tune.sower_first_wave);
    w.sower_timer = 0.5f;
    run(60);
    CHECK(sower_count(&w.critters) == 1);
    run((int)(tune.sower_gap_max * 4.0f * (float)GAME_TICK_RATE));
    CHECK(sower_count(&w.critters) <= tune.sower_max_alive);
}

/* A Sower stays in the band above the root zone, drops seeds, and the seeds
 * sprout into crystals; then it leaves. */
static void test_sower_sows(void)
{
    playing_on(91, tune.sower_first_wave);
    CHECK(sower_spawn_now(&w));
    bool dropped = false, sprouted = false, in_band = true;
    for (int t = 0; t < (int)((tune.sower_life + tune.seed_sprout_time + 10.0f) * (float)GAME_TICK_RATE); t++) {
        run(1);
        dropped  = dropped || saw_event(&w, EVT_SEED_DROPPED, -1);
        sprouted = sprouted || saw_event(&w, EVT_SEED_SPROUTED, -1);
        const Sower *o = &w.critters.sowers[0];
        if (o->alive && o->life > 0.0f) in_band = in_band && o->pos.y <= critter_band_bottom() + 0.01f;
    }
    CHECK(dropped && sprouted && in_band);
    CHECK(grid_count_crystals(&w.grid, grid_root_row(), GRID_ROWS - 1) == 0);   /* never in the root zone */
    CHECK(sower_count(&w.critters) == 0);                                        /* it left */
}

/* A seed shot before it sprouts scores and never grows. */
static void test_seed_shot(void)
{
    playing_on(92, tune.sower_first_wave);
    w.critters.seeds[0] = (Seed){ .active = true, .col = 10, .row = 10, .timer = tune.seed_sprout_time };
    int score = w.score;
    CHECK(creatures_shot(&w, grid_cell_center(10, 10)));
    CHECK(!w.critters.seeds[0].active && w.score > score && saw_event(&w, EVT_SEED_SHOT, -1));
    run((int)((tune.seed_sprout_time + 1.0f) * (float)GAME_TICK_RATE));
    CHECK(!grid_has_crystal(&w.grid, 10, 10) && seeds_active() == 0);
    /* Shooting the Sower itself. */
    CHECK(sower_spawn_now(&w));
    CHECK(creatures_shot(&w, w.critters.sowers[0].pos) && sower_count(&w.critters) == 0);
}

/* A Wisp crossing a row of crystals blights some; it never blights a bloom. */
static void test_wisp_blights(void)
{
    playing_on(93, tune.wisp_first_wave);
    CHECK(wisp_spawn_now(&w));
    Wisp *o = &w.critters.wisps[0];
    int row;
    int unused;
    grid_cell_at(vec2(10.0f, o->base_y), &unused, &row);
    for (int c = 0; c < GRID_COLS; c++) {
        for (int r = row - 3; r <= row + 3; r++) grid_set(&w.grid, c, r, (c % 5 == 0) ? CELL_BLOOM : CELL_CRYSTAL);
    }
    bool told = false;
    for (int t = 0; t < 60 * 30 && wisp_count(&w.critters) > 0; t++) {
        run(1);
        told = told || saw_event(&w, EVT_BLIGHT_SPREAD, 1);
    }
    CHECK(told && blighted() > 0 && blighted() <= tune.blight_max);
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            if (w.grid.blight[r][c]) CHECK(w.grid.cells[r][c] != CELL_BLOOM);
        }
    }
}

/* Blight spreads to neighbours over time, never past blight_max; it never
 * regrows and a blighted lumen pays no harvest. */
static void test_blight_spreads(void)
{
    playing_on(94, tune.wisp_first_wave);
    for (int r = 6; r < 16; r++) {
        for (int c = 5; c < 30; c++) grid_set(&w.grid, c, r, CELL_CRYSTAL);
    }
    w.grid.blight[10][10] = true;
    w.blight_timer = 0.0f;
    run((int)(tune.blight_spread_time * 6.0f * (float)GAME_TICK_RATE));
    CHECK(blighted() > 1);
    run((int)(tune.blight_spread_time * (float)(tune.blight_max + 20) * (float)GAME_TICK_RATE));
    CHECK(blighted() == tune.blight_max);
    /* No regrowth while blighted. */
    w.grid.hp[10][10] = 1;
    run((int)((tune.crystal_regrow_seconds + 1.0f) * (float)GAME_TICK_RATE));
    CHECK(w.grid.hp[10][10] == 1);
    /* A blighted lumen isn't bright. */
    grid_clear(&w.grid);
    grid_set(&w.grid, 3, 3, CELL_LUMEN);
    CHECK(grid_count_bright_lumens(&w.grid) == 1);
    w.grid.blight[3][3] = true;
    CHECK(grid_count_bright_lumens(&w.grid) == 0);
}

/* A shot cleanses a blighted crystal and every blighted one touching it,
 * without chipping them; breaking a blighted crystal ends its blight. */
static void test_cleanse(void)
{
    playing_on(95, tune.wisp_first_wave);
    for (int c = 10; c <= 13; c++) {
        grid_set(&w.grid, c, 8, CELL_CRYSTAL);
        w.grid.blight[8][c] = true;
    }
    int hp = w.grid.hp[8][11], score = w.score;
    CHECK(blight_shot(&w, 11, 8));
    CHECK(!w.grid.blight[8][10] && !w.grid.blight[8][11] && !w.grid.blight[8][12]);
    CHECK(w.grid.blight[8][13]);                                  /* two away: still blighted */
    CHECK(w.grid.hp[8][11] == hp && saw_event(&w, EVT_BLIGHT_CLEANSED, 3));
    CHECK(w.score >= score + 3 * tune.score_cleanse);
    while (!grid_damage(&w.grid, 13, 8)) { }
    CHECK(!w.grid.blight[8][13]);
}

/* A Coil whose head touches blight is frenzied: faster for a while. */
static void test_frenzy(void)
{
    playing_on(96, tune.wisp_first_wave);
    w.coils.steps_per_second = 4.0f;
    run(60 * 2);                                      /* let the wave's Coil come in */
    Coil *c = &w.coils.coils[0];
    CHECK(c->active);
    const CoilSegment *h = &w.coils.segs[c->first];
    int col = SDL_clamp(h->col, 1, GRID_COLS - 2), row = SDL_clamp(h->row + 1, 0, GRID_ROWS - 1);
    grid_set(&w.grid, col, row, CELL_CRYSTAL);
    w.grid.blight[row][col] = true;
    w.coils.segs[c->first].col = col;                 /* sit the head right above it */
    w.coils.segs[c->first].row = row - 1;
    run(1);
    CHECK(c->frenzy > 0.0f && saw_event(&w, EVT_COIL_FRENZIED, -1));
}

/* A Weaver flies to a gap, spins, and leaves a thread there. The thread
 * blocks shots and Coils; breaking an anchor cuts it. */
static void test_weaver_thread(void)
{
    playing_on(97, tune.weaver_first_wave);
    grid_set(&w.grid, 10, 9, CELL_CRYSTAL);
    grid_set(&w.grid, 14, 9, CELL_CRYSTAL);
    CHECK(weaver_spawn_now(&w));                       /* the only gap there is */
    CHECK(w.critters.weavers[0].row == 9 && w.critters.weavers[0].col_a == 10 && w.critters.weavers[0].col_b == 14);
    bool spun = false;
    for (int t = 0; t < 60 * 20 && !spun; t++) {
        run(1);
        spun = saw_event(&w, EVT_THREAD_SPUN, -1);
    }
    CHECK(spun && w.grid.thread[9][11] && w.grid.thread[9][13] && !w.grid.thread[9][10]);
    CHECK(grid_blocked(&w.grid, 12, 9));               /* a Coil turns at it */
    run(60 * 3);                                       /* the Weaver has flown off */
    CHECK(weaver_count(&w.critters) == 0);
    CHECK(creatures_shot(&w, grid_cell_center(12, 9)) && saw_event(&w, EVT_THREAD_HIT, -1));
    world_grow_crystal_at(&w, 12, 9);
    CHECK(!grid_has_crystal(&w.grid, 12, 9));          /* nothing grows on a thread */
    while (!grid_damage(&w.grid, 14, 9)) { }
    run(1);
    CHECK(saw_event(&w, EVT_THREAD_CUT, -1) && !w.grid.thread[9][12] && !grid_blocked(&w.grid, 12, 9));
}

/* A Weaver shot while it spins leaves no thread; the lance cuts threads. */
static void test_weaver_shot_and_lance(void)
{
    playing_on(98, tune.weaver_first_wave);
    grid_set(&w.grid, 20, 7, CELL_CRYSTAL);
    grid_set(&w.grid, 23, 7, CELL_CRYSTAL);
    CHECK(weaver_spawn_now(&w));
    w.critters.weavers[0].elite = false;   /* (by chance it may arrive an Elite, which takes several shots: this test is about a plain one) */
    w.critters.weavers[0].hp = 0;
    for (int t = 0; t < 60 * 20 && w.critters.weavers[0].state != WEAVER_SPINNING; t++) run(1);
    CHECK(creatures_shot(&w, w.critters.weavers[0].pos) && weaver_count(&w.critters) == 0);
    run((int)((tune.weaver_spin_time + 1.0f) * (float)GAME_TICK_RATE));
    CHECK(!w.grid.thread[7][21]);
    /* A thread, by hand, and the lance through its middle. */
    w.critters.threads[0] = (Thread){ .active = true, .row = 7, .col_a = 20, .col_b = 23 };
    w.grid.thread[7][21] = w.grid.thread[7][22] = true;
    creatures_lance(&w, grid_cell_center(21, 7).x, tune.lance_half_width, (float)GAME_HEIGHT);
    CHECK(!w.critters.threads[0].active && !w.grid.thread[7][21] && saw_event(&w, EVT_THREAD_CUT, -1));
}

/* The dev cheat brings the creatures in turn. */
static void test_cheat(void)
{
    playing_on(99, 1);
    grid_set(&w.grid, 10, 9, CELL_CRYSTAL);
    grid_set(&w.grid, 13, 9, CELL_CRYSTAL);
    for (int i = 0; i < 4; i++) world_cheat_spawn_creature(&w);
    CHECK(moth_count(&w.moths) == 1 && sower_count(&w.critters) == 1 && wisp_count(&w.critters) == 1 && weaver_count(&w.critters) == 1);
    CHECK(w.cheated);
}

int main(void)
{
    test_when_they_come();
    test_sower_sows();
    test_seed_shot();
    test_wisp_blights();
    test_blight_spreads();
    test_cleanse();
    test_frenzy();
    test_weaver_thread();
    test_weaver_shot_and_lance();
    test_cheat();
    return test_finish();
}
