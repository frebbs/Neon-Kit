/* =============================================================================
 * tests/test_creatures.c: the creatures (for now the Lantern Moth:
 * game/moth.c, game/world_creatures.c)
 * ============================================================================= */

#include "test_common.h"
#include "game/tuning.h"
#include "game/world_internal.h"

static World w;
static Input in;

/* Playing on 'wave' with the Coils held still and the field empty, so only
 * the moths matter. */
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
    grid_clear(&w.grid);
}

static void run(int ticks)
{
    for (int t = 0; t < ticks; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
}

static void test_when_they_come(void)
{
    playing_on(81, 1);
    run((int)((tune.moth_gap_max + 1.0f) * (float)GAME_TICK_RATE));
    CHECK(moth_count(&w.moths) == 0);                  /* not on wave 1 */
    playing_on(81, tune.moth_first_wave);
    bool arrived = false;
    for (int t = 0; t < (int)((tune.moth_gap_min + 1.0f) * (float)GAME_TICK_RATE) && !arrived; t++) {
        run(1);
        arrived = saw_event(&w, EVT_MOTH_ARRIVED, -1);
    }
    CHECK(arrived && moth_count(&w.moths) == 1);
    run((int)(tune.moth_gap_max * 4.0f * (float)GAME_TICK_RATE));
    CHECK(moth_count(&w.moths) <= tune.moth_max_alive);
}

/* It sinks into the root zone, hunts the Pruner, then leaves. */
static void test_flight(void)
{
    moth_swarm_clear(&w.moths);
    Rng rng;
    rng_seed(&rng, 5, 1);
    float zone = ((float)grid_root_row() + (float)GRID_ROWS) * 0.5f * GRID_CELL;
    Moth *m = moth_spawn(&w.moths, &rng, zone, false);
    CHECK(m != NULL && m->pos.y < (float)grid_root_row() * GRID_CELL);
    bool reached = false, left = false;
    for (int t = 0; t < 60 * 60 && !left; t++) {
        moth_update(&w.moths, 300.0f, GAME_TICK_DT);
        reached = reached || m->pos.y >= (float)grid_root_row() * GRID_CELL;
        left = !m->alive;
    }
    CHECK(reached && left);
}

/* It eats the crystal under it; a lumen makes it brighter and worth more. */
static void test_eats_and_scores(void)
{
    playing_on(82, tune.moth_first_wave);
    w.moth_timer = 1000.0f;                            /* no others */
    Moth *m = moth_spawn(&w.moths, &w.rng, 300.0f, false);
    int col, row;
    run(1);
    grid_cell_at(m->pos, &col, &row);
    grid_set(&w.grid, col, row, CELL_LUMEN);           /* right under it... */
    creatures_update(&w, 0.0f);                        /* ...and a tick of no time: it stays put and eats */
    CHECK(!grid_has_crystal(&w.grid, col, row) && m->lumens == 1 && saw_event(&w, EVT_MOTH_ATE, 1));
    int score = w.score;
    CHECK(creatures_shot(&w, m->pos) && !m->alive);
    CHECK(w.score >= score + tune.score_moth + tune.score_moth_lumen);
}

/* Touching one costs a life; a Harvest Run moth is harmless and eats nothing. */
static void test_touch(void)
{
    playing_on(83, tune.moth_first_wave);
    w.moth_timer = 1000.0f;
    w.pruner.invuln = 0.0f;
    Moth *m = moth_spawn(&w.moths, &w.rng, w.pruner.pos.y, false);
    m->centre = w.pruner.pos;
    m->spin = 0.0f;
    m->settle_y = m->centre.y;
    m->angle = SDL_PI_F * 0.5f;                       /* sin = 1: below the centre by... */
    m->centre.y = w.pruner.pos.y - tune.moth_loop_radius * 0.6f;   /* ...exactly this */
    m->settle_y = m->centre.y;
    int lives = w.lives;
    run(1);
    CHECK(!w.pruner.alive && w.lives == lives - 1);
    /* Harmless: */
    moth_swarm_clear(&w.moths);
    w.phase = PHASE_HARVEST_RUN;
    Moth *h = moth_spawn(&w.moths, &w.rng, 300.0f, true);
    int col, row;
    run(1);
    grid_cell_at(h->pos, &col, &row);
    grid_set(&w.grid, col, row, CELL_LUMEN);
    creatures_update(&w, 0.0f);
    CHECK(grid_has_crystal(&w.grid, col, row));
}

/* The Harvest Run brings harmless moths; a wave's end sends moths away. */
static void test_run_and_scatter(void)
{
    playing_on(84, tune.moth_first_wave);
    w.moth_timer = 1000.0f;                            /* no new ones */
    moth_spawn(&w.moths, &w.rng, 300.0f, false);
    creatures_scatter(&w);
    CHECK(w.moths.moths[0].leaving);
    run(60 * 20);
    CHECK(moth_count(&w.moths) == 0);
    creatures_harvest_run(&w);
    CHECK(moth_count(&w.moths) == tune.harvest_run_moths);
    for (int i = 0; i < MOTH_MAX; i++) {
        if (w.moths.moths[i].alive) CHECK(w.moths.moths[i].harmless);
    }
}

int main(void)
{
    test_when_they_come();
    test_flight();
    test_eats_and_scores();
    test_touch();
    test_run_and_scatter();
    return test_finish();
}
