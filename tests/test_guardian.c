/* =============================================================================
 * tests/test_guardian.c: the Lattice Wyrm (Glasswood's guardian) and the
 * Harvest Run (game/world_guardian.c)
 * ============================================================================= */

#include "test_common.h"
#include "game/coil.h"
#include "game/tuning.h"
#include "game/world_internal.h"
#include "core/app.h"   /* app_music_for_world */

static World w;
static Input in;

/* A game on its first guardian wave, the Wyrm just arrived and held still. */
static void to_guardian(Uint64 seed)
{
    start_game(&w, seed, DIFFICULTY_NORMAL);
    SDL_memset(&in, 0, sizeof in);
    world_cheat_set_infinite_lives(&w, true);
    while (!guardian_wave(w.wave)) world_cheat_skip_wave(&w);
    for (int t = 0; t < 600 && coil_segments_alive(&w.coils) == 0; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    w.coils.steps_per_second = 0.0f;
}

static int wyrm_first(void)
{
    for (int k = 0; k < COIL_MAX; k++) {
        if (w.coils.coils[k].active) return w.coils.coils[k].first;
    }
    return -1;
}

static void test_arrives(void)
{
    to_guardian(71);
    CHECK(app_music_for_world(&w) == MUSIC_GUARDIAN);   /* its own track */
    CHECK(w.guardian && w.wave == tune.wyrm_every && w.phase == PHASE_PLAYING);
    CHECK(coil_segments_alive(&w.coils) == tune.wyrm_length);
    int head = wyrm_first();
    CHECK(head >= 0 && w.coils.segs[head].armour == tune.wyrm_head_armour);
    CHECK(w.coils.segs[head + 1].kind == SEG_CORE && w.coils.segs[head + 2].kind == SEG_PLATE);
    CHECK(w.wyrm_cores_total == tune.wyrm_length / 2 && w.wyrm_cores_alive == w.wyrm_cores_total);
    CHECK(w.palette == 0);                            /* Glasswood's own look */
}

static void test_armour_and_plates(void)
{
    to_guardian(72);
    int head = wyrm_first();
    int alive = coil_segments_alive(&w.coils);
    /* A plate: the shot glances off. */
    CHECK(guardian_shot(&w, head + 2) && coil_segments_alive(&w.coils) == alive);
    /* The head: every hit but the last glances off. */
    for (int i = 1; i < tune.wyrm_head_armour; i++) CHECK(guardian_shot(&w, head) && coil_segments_alive(&w.coils) == alive);
    guardian_shot(&w, head);
    CHECK(coil_segments_alive(&w.coils) == alive - 1);
    /* The core behind it is the new head: it gets its armour on the first
     * tick after the head's hit-stop. */
    run_ticks(&w, &in, tune.hitstop_head + 1);
    CHECK(coil_is_head(&w.coils, head + 1) && w.coils.segs[head + 1].armour == tune.wyrm_split_head_armour);
}

static void test_core_cuts_and_crumbles(void)
{
    to_guardian(73);
    int head = wyrm_first();
    int score = w.score;
    /* Break core 3 (head+3): the Wyrm is cut there; the piece behind gets a head. */
    guardian_shot(&w, head + 3);
    CHECK(w.score > score && !w.coils.segs[head + 3].alive);
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(coil_is_head(&w.coils, head + 4) && w.coils.segs[head + 4].armour == tune.wyrm_split_head_armour);
    CHECK(w.wyrm_cores_alive == w.wyrm_cores_total - 1);
    /* Break core 1: the piece in front is now head + 0 alone, no core: it crumbles. */
    guardian_shot(&w, head + 1);
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(!w.coils.segs[head].alive && saw_event(&w, EVT_WYRM_CRUMBLED, -1));
}

static void test_phases(void)
{
    to_guardian(74);
    int head = wyrm_first();
    bool moulted = false, frenzied = false;
    for (int i = head + 1; i < head + tune.wyrm_length; i += 2) {   /* every core, front to back */
        guardian_shot(&w, i);
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        moulted  = moulted  || saw_event(&w, EVT_WYRM_PHASE, 1);
        frenzied = frenzied || saw_event(&w, EVT_WYRM_PHASE, 2);
        if (w.phase != PHASE_PLAYING) break;
    }
    CHECK(moulted && frenzied);
    /* No core left anywhere: every piece crumbled, the Wyrm is beaten, the Harvest Run is on. */
    for (int t = 0; t < 5 && w.phase == PHASE_PLAYING; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    CHECK(w.phase == PHASE_HARVEST_RUN && !w.guardian);
}

static void test_harvest_run(void)
{
    to_guardian(75);
    int lumens_before = 0;
    grid_set(&w.grid, 12, 9, CELL_LUMEN);              /* part of the real field: it must come back (a lumen: the one kind the next grove never changes) */
    w.grid.hp[9][12] = 2;                              /* ...damage and all (the run's own lumens have 1) */
    for (int k = 0; k < COIL_MAX; k++) w.coils.coils[k].active = false;   /* the Wyrm, gone at once */
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_HARVEST_RUN && saw_event(&w, EVT_WYRM_DEFEATED, -1) && saw_event(&w, EVT_HARVEST_RUN_STARTED, -1));
    CHECK(app_music_for_world(&w) == MUSIC_GAME);       /* back to the grove's track */
    CHECK(world_music_intensity(&w) > 0.5f);            /* and bright, not the calm layer */
    lumens_before = grid_count_kind(&w.grid, CELL_LUMEN);
    CHECK(lumens_before > 20);
    int score = w.score, lives = w.lives;
    for (int t = 0; t < 4 * GAME_TICK_RATE; t++) {   /* shoot for four seconds */
        fake_input(&in, true, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    CHECK(w.run_lumens > 0 && w.score >= score + w.run_lumens * tune.harvest_run_score && w.lives == lives);
    for (int t = 0; t < (int)(tune.harvest_run_time * (float)GAME_TICK_RATE) && w.phase == PHASE_HARVEST_RUN; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    /* The run is over: the field is back, and the game waits on CHOOSE 1 OF 3
     * (world_upgrades.c; tests/test_rewards.c looks at the choice itself). */
    CHECK(w.phase == PHASE_UPGRADE && w.wave == tune.wyrm_every && !w.guardian);
    CHECK(w.grid.cells[9][12] == CELL_LUMEN && w.grid.hp[9][12] == 2);   /* the field as it was before the run */
    for (int t = 0; t < (int)((tune.upgrade_input_delay + 0.5f) * (float)GAME_TICK_RATE); t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    fake_input(&in, true, 0.0f);                       /* FIRE takes the card under the cursor */
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == tune.wyrm_every + 1 && !w.guardian);
    CHECK(w.grid.cells[9][12] == CELL_LUMEN);          /* still there in the next grove (a lumen never changes kind) */
}

static void test_lance_pierces_plates(void)
{
    to_guardian(76);
    int head = wyrm_first();
    int col, row;
    grid_cell_at(w.pruner.pos, &col, &row);
    grid_clear(&w.grid);
    for (int i = 0; i < 4; i++) {                    /* four segments, upright in the Pruner's column */
        CoilSegment *s = &w.coils.segs[head + 2 + i];
        s->col = s->prev_col = col;
        s->row = s->prev_row = 8 + i;
    }
    w.lance_charge = tune.lance_crystals;
    int alive = coil_segments_alive(&w.coils);
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(saw_event(&w, EVT_LANCE_FIRED, -1) && coil_segments_alive(&w.coils) <= alive - 4);
}

/* A death in a guardian wave: the Wyrm carries on where it is, armour and all. */
static void test_death_keeps_the_wyrm(void)
{
    to_guardian(77);
    world_cheat_set_infinite_lives(&w, false);
    int head = wyrm_first();
    int col, row;
    grid_cell_at(w.pruner.pos, &col, &row);
    w.coils.segs[head].col = w.coils.segs[head].prev_col = col;
    w.coils.segs[head].row = w.coils.segs[head].prev_row = row;
    w.pruner.invuln = 0.0f;
    run_ticks(&w, &in, (int)(tune.pruner_dead_time * (float)GAME_TICK_RATE) + 3);
    CHECK(w.pruner.alive && w.guardian && w.coils.segs[head].kind == SEG_PLATE && w.coils.segs[head].armour == tune.wyrm_head_armour);
}

int main(void)
{
    test_arrives();
    test_armour_and_plates();
    test_core_cuts_and_crumbles();
    test_phases();
    test_harvest_run();
    test_lance_pierces_plates();
    test_death_keeps_the_wyrm();
    return test_finish();
}
