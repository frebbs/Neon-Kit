/* =============================================================================
 * tests/test_coils.c: Coil movement, following, splitting, and the rules
 * around them (shots, crystals left behind, the Pruner, waves, game over)
 * ============================================================================= */

#include "test_common.h"
#include "game/coil.h"
#include "game/demo_bot.h"
#include "game/grove.h"
#include "game/layout.h"
#include "game/tuning.h"

static CoilField f;
static Grid g;
static World w;
static Input in;

/* Steps the Coils exactly 'steps' cells (one step per call at this speed). */
static void step(int steps)
{
    for (int i = 0; i < steps; i++) coil_update(&f, &g, 1.0f / f.steps_per_second);
}

static void test_enters_and_follows(void)
{
    grid_clear(&g);
    coil_field_clear(&f, 10.0f);
    CHECK(coil_spawn(&f, 5, 1, +1));
    CHECK(coil_segments_alive(&f) == 5);
    step(6);
    /* The head has walked in from the left; the body follows one cell apart. */
    CHECK(f.segs[0].col == 5 && f.segs[0].row == 1);
    for (int i = 1; i < 5; i++) CHECK(f.segs[i].col == 5 - i && f.segs[i].row == 1);
    CHECK(coil_is_head(&f, 0) && !coil_is_head(&f, 1));
}

static void test_turns_at_crystal_and_edge(void)
{
    grid_clear(&g);
    coil_field_clear(&f, 10.0f);
    grid_set_crystal(&g, 4, 1);
    coil_spawn(&f, 3, 1, +1);
    step(4);                       /* cols -1 -> 3 */
    CHECK(f.segs[0].col == 3 && f.segs[0].row == 1);
    step(1);                       /* blocked by the crystal at 4: down a row, turned round */
    CHECK(f.segs[0].col == 3 && f.segs[0].row == 2 && f.segs[0].dir_x == -1);
    step(3);                       /* back to the left edge */
    CHECK(f.segs[0].col == 0 && f.segs[0].row == 2);
    step(1);                       /* the edge blocks too */
    CHECK(f.segs[0].col == 0 && f.segs[0].row == 3 && f.segs[0].dir_x == 1);
    /* The body took the same path: the segment behind is where the head was. */
    CHECK(f.segs[1].col == 0 && f.segs[1].row == 2);
}

/* A crystal in the entry cell: the head moves one row down OUTSIDE the
 * field, still facing in, and enters on the row below. */
static void test_entry_cell_blocked(void)
{
    grid_clear(&g);
    coil_field_clear(&f, 10.0f);
    const int row = tune.coil_entry_row;
    grid_set_crystal(&g, 0, row);
    grid_set_crystal(&g, GRID_COLS - 1, row);
    coil_spawn(&f, 3, row, +1);
    coil_spawn(&f, 3, row, -1);
    step(1);
    CHECK(f.segs[0].col == -1 && f.segs[0].row == row + 1 && f.segs[0].dir_x == 1);
    CHECK(f.segs[3].col == GRID_COLS && f.segs[3].row == row + 1 && f.segs[3].dir_x == -1);
    step(1);
    CHECK(f.segs[0].col == 0 && f.segs[0].row == row + 1);
    CHECK(f.segs[3].col == GRID_COLS - 1 && f.segs[3].row == row + 1);
    CHECK(grid_has_crystal(&g, 0, row));   /* walked round it, not through it */
}

static void test_turns_early(void)
{
    grid_clear(&g);
    coil_field_clear(&f, 10.0f);
    const int row = tune.coil_entry_row + 2;
    grid_set_crystal(&g, 6, row);        /* the wall ahead */
    grid_set_crystal(&g, 5, row + 1);    /* and a crystal where it would drop */
    coil_spawn(&f, 3, row, +1);
    step(6);                             /* cols -1 -> 5 */
    CHECK(f.segs[0].col == 5 && f.segs[0].row == row);
    step(1);                             /* turns early: down AND one back, under its neck */
    CHECK(f.segs[0].col == 4 && f.segs[0].row == row + 1 && f.segs[0].dir_x == -1);
}

/* The bug the author saw: a Coil circling in one place. Above the root zone
 * a head must only ever go down, and so never visit the same cell twice,
 * whatever the field looks like. A dense random field, several seeds. */
static void test_never_circles(void)
{
    for (Uint64 seed = 1; seed <= 20; seed++) {
        Rng rng;
        rng_seed(&rng, seed, 7u);
        grid_clear(&g);
        for (int row = tune.coil_entry_row + 1; row < grid_root_row(); row++) {
            for (int col = 0; col < GRID_COLS; col++) {
                if (rng_float01(&rng) < 0.35f) grid_set_crystal(&g, col, row);
            }
        }
        coil_field_clear(&f, 10.0f);
        coil_spawn(&f, 6, tune.coil_entry_row, (seed % 2) ? 1 : -1);
        static bool seen[GRID_ROWS][GRID_COLS];
        SDL_memset(seen, 0, sizeof seen);
        int last_row = 0;
        bool ok = true;
        for (int i = 0; i < 4000 && f.segs[0].row < grid_root_row(); i++) {
            step(1);
            const CoilSegment *h = &f.segs[0];
            if (h->col < 0 || h->col >= GRID_COLS || h->row >= grid_root_row()) continue;
            if (h->row < last_row || seen[h->row][h->col]) ok = false;
            seen[h->row][h->col] = true;
            last_row = h->row;
        }
        CHECK(ok && f.segs[0].row >= grid_root_row());   /* and it got down */
    }
}

static void test_stays_in_root_zone(void)
{
    grid_clear(&g);
    coil_field_clear(&f, 10.0f);
    coil_spawn(&f, 2, GRID_ROWS - 1, +1);    /* start on the bottom row */
    int bounces = 0, min_row = GRID_ROWS, max_row = 0;
    for (int i = 0; i < 2000; i++) {
        bounces += coil_update(&f, &g, 1.0f / f.steps_per_second);
        min_row = SDL_min(min_row, f.segs[0].row);
        max_row = SDL_max(max_row, f.segs[0].row);
    }
    CHECK(bounces > 0);                        /* it turned back up at the bottom */
    CHECK(max_row == GRID_ROWS - 1);
    CHECK(min_row == grid_root_row());         /* and never climbed out of the root zone */
    CHECK(coil_in_root_zone(&f));
}

/* Each Coil has its own clock: one at double speed covers twice the cells. */
static void test_own_speed(void)
{
    grid_clear(&g);
    coil_field_clear(&f, 10.0f);
    coil_spawn(&f, 3, tune.coil_entry_row, +1);
    coil_spawn(&f, 3, tune.coil_entry_row + 4, +1);
    f.coils[1].speed = 2.0f;
    for (int t = 0; t < 60; t++) coil_update(&f, &g, GAME_TICK_DT);   /* one second: 10 steps, and 20 */
    CHECK(f.segs[f.coils[0].first].col == 9 && f.segs[f.coils[1].first].col == 19);
    /* A cut keeps the pace: the piece behind is just as fast. */
    CoilHit hit = coil_shoot(&f, f.coils[1].first + 1);
    CHECK(hit.split);
    for (int k = 0; k < COIL_MAX; k++) {
        if (f.coils[k].active && f.coils[k].first == f.coils[1].first + 2) CHECK(f.coils[k].speed == 2.0f);
    }
}

static void test_split(void)
{
    grid_clear(&g);
    coil_field_clear(&f, 10.0f);
    coil_spawn(&f, 7, 1, +1);
    step(10);
    /* Shoot the middle (segment 3): two Coils of 3, the piece behind led by segment 4. */
    CoilHit hit = coil_shoot(&f, 3);
    CHECK(hit.hit && !hit.head && hit.split);
    CHECK(hit.col == f.segs[3].col && hit.row == 1);
    CHECK(coil_segments_alive(&f) == 6);
    CHECK(coil_is_head(&f, 0) && coil_is_head(&f, 4));
    /* Shoot a head: the next segment leads, no "split". */
    hit = coil_shoot(&f, 0);
    CHECK(hit.hit && hit.head && !hit.split);
    CHECK(coil_is_head(&f, 1) && coil_segments_alive(&f) == 5);
    /* Shoot a tail end: nothing behind it. */
    hit = coil_shoot(&f, 6);
    CHECK(hit.hit && !hit.split && coil_segments_alive(&f) == 4);
    /* A dead segment can't be shot twice. */
    CHECK(!coil_shoot(&f, 3).hit);
    /* Both pieces keep moving on their own. */
    int head_a = f.segs[1].col, head_b = f.segs[4].col;
    step(2);
    CHECK(f.segs[1].col == head_a + 2 && f.segs[4].col == head_b + 2);
    /* Every last one shot: the field is clear. */
    coil_shoot(&f, 1); coil_shoot(&f, 2); coil_shoot(&f, 4); coil_shoot(&f, 5);
    CHECK(coil_segments_alive(&f) == 0);
}

static void test_pool_limits(void)
{
    coil_field_clear(&f, 10.0f);
    CHECK(!coil_spawn(&f, COIL_SEG_MAX + 1, 1, +1));
    CHECK(!coil_spawn(&f, 0, 1, +1));
    CHECK(coil_spawn(&f, COIL_SEG_MAX, 1, -1));
    CHECK(!coil_spawn(&f, 1, 1, +1));            /* the segment array is full */
    CHECK(f.segs[0].col == GRID_COLS && f.segs[0].dir_x == -1);   /* enters from the right */
}

/* Runs the World until it is PLAYING and the first Coil is on the field. */
static void to_playing(Uint64 seed)
{
    start_game(&w, seed, DIFFICULTY_NORMAL);
    SDL_memset(&in, 0, sizeof in);
    for (int t = 0; t < 600 && !(w.phase == PHASE_PLAYING && coil_segments_alive(&w.coils) > 0 && w.coils.segs[0].col > 3); t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
}

static void test_shot_cuts_coil(void)
{
    to_playing(11);
    CHECK(w.phase == PHASE_PLAYING);
    int before = coil_segments_alive(&w.coils);
    CHECK(before == world_wave_coil_length(1));
    /* Put a shot right under the third segment and let the rules run. */
    Vec2 target = coil_segment_pos(&w.coils, 2, w.coils.coils[0].progress);
    w.pruner.shots[0] = (Shot){ .pos = vec2(target.x, target.y + 30.0f), .prev_pos = vec2(target.x, target.y + 30.0f), .dir = SHOT_UP, .active = true };
    int score = w.score;
    bool shot = false, split = false;
    for (int t = 0; t < 5 && !shot; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        shot = saw_event(&w, EVT_SEGMENT_SHOT, 0);
        split = saw_event(&w, EVT_COIL_SPLIT, -1);
    }
    CHECK(shot && split);
    CHECK(coil_segments_alive(&w.coils) == before - 1);
    CHECK(w.score == score + tune.score_segment && w.combo == 1);
    /* A second segment straight after: the combo goes to x2 and doubles its points. */
    target = coil_segment_pos(&w.coils, 0, w.coils.coils[0].progress);
    w.pruner.shots[0] = (Shot){ .pos = vec2(target.x, target.y + 30.0f), .prev_pos = vec2(target.x, target.y + 30.0f), .dir = SHOT_UP, .active = true };
    score = w.score;
    bool combo_up = false;
    for (int t = 0; t < 5 && w.score == score; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        combo_up = combo_up || saw_event(&w, EVT_COMBO_CHANGED, 2);
    }
    CHECK(combo_up && w.combo == 2 && w.score == score + tune.score_head * 2);
    /* Left alone, it runs out and drops back to 1. */
    run_ticks(&w, &in, (int)(tune.combo_window * (float)GAME_TICK_RATE) + 2 + tune.hitstop_head);   /* (the head's hit-stop holds the clock for a moment) */
    CHECK(w.combo == 1 && w.hitstop == 0);
    CHECK(!w.pruner.shots[0].active);
    CHECK(grid_count_crystals(&w.grid, 0, tune.coil_entry_row) == 2);   /* each left a crystal on the entry row */
}

static void test_shot_chips_crystal(void)
{
    start_game(&w, 3, DIFFICULTY_NORMAL);
    int col, row;
    grid_cell_at(w.pruner.pos, &col, &row);
    for (int r = 0; r < row; r++) w.grid.cells[r][col] = CELL_EMPTY;   /* a clear lane... */
    grid_set_crystal(&w.grid, col, row - 4);                            /* ...with one crystal in it */
    int hits = 0, broken = 0, fired = 0;
    for (int t = 0; t < 100 && broken == 0; t++) {
        fake_input(&in, true, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        hits += saw_event(&w, EVT_CRYSTAL_HIT, -1);
        broken += saw_event(&w, EVT_CRYSTAL_BROKEN, -1);
        fired += saw_event(&w, EVT_SHOT_FIRED, -1);
        CHECK(pruner_shots_active(&w.pruner) <= tune.pruner_shots);   /* one in flight at a time */
    }
    CHECK(hits == tune.crystal_hp - 1 && broken == 1 && fired == tune.crystal_hp);
    CHECK(w.grid.cells[row - 4][col] == CELL_EMPTY);
    CHECK(w.score == tune.score_crystal);
}

static void test_pruner_stays_in_root_zone(void)
{
    start_game(&w, 4, DIFFICULTY_NORMAL);
    grid_clear(&w.grid);
    for (int t = 0; t < 300; t++) {            /* push up and left for 5 s */
        fake_input(&in, false, -1.0f);
        in.move_y = -1.0f;
        world_update(&w, &in, GAME_TICK_DT);
    }
    float half = tune.pruner_size * 0.5f;
    CHECK(SDL_fabsf(w.pruner.pos.x - SDL_max(tune.pruner_edge_margin, half)) < 0.01f);   /* stays fully on screen */
    CHECK(SDL_fabsf(w.pruner.pos.y - ((float)grid_root_row() * GRID_CELL + half)) < 0.01f);
    /* A crystal stops it: it can't be pushed through. */
    grid_set_crystal(&w.grid, 6, grid_root_row());
    for (int t = 0; t < 300; t++) {
        fake_input(&in, false, 1.0f);
        in.move_y = -1.0f;
        world_update(&w, &in, GAME_TICK_DT);
    }
    CHECK(w.pruner.pos.x < 6.0f * GRID_CELL - half + 0.01f);
    in.move_y = 0.0f;
}

/* Puts the first Coil's head on the Pruner's cell (the Pruner itself can't
 * be moved up to a Coil: the rules keep it in the root zone). */
static void head_onto_pruner(void)
{
    int col, row;
    grid_cell_at(w.pruner.pos, &col, &row);
    CoilSegment *h = &w.coils.segs[w.coils.coils[0].first];
    h->col = h->prev_col = col;
    h->row = h->prev_row = row;
}

static void test_coil_kills_and_game_over(void)
{
    to_playing(21);
    int lives = w.lives;
    /* Stand on the head: a life goes, then a new Pruner, invulnerable. */
    head_onto_pruner();
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(!w.pruner.alive && w.lives == lives - 1 && saw_event(&w, EVT_PLAYER_HIT, -1));
    /* While it's gone, cut the Coil in two (a middle segment) and hold
     * everything still: two heads, deep in the field. */
    CHECK(coil_shoot(&w.coils, w.coils.coils[0].first + 3).split);
    int alive = coil_segments_alive(&w.coils);
    w.coils.steps_per_second = 0.0f;
    run_ticks(&w, &in, (int)(tune.pruner_dead_time * (float)GAME_TICK_RATE) + 3);
    CHECK(w.pruner.alive && w.pruner.invuln > 0.0f && w.phase == PHASE_PLAYING);
    CHECK(SDL_fabsf(w.pruner.pos.x - (float)GAME_WIDTH * 0.5f) < 1.0f);   /* bottom centre again */
    /* The Coils went back to the top: every survivor is on the entry row
     * again, none was lost, and the two pieces joined into one Coil. */
    CHECK(coil_segments_alive(&w.coils) == alive);
    int coils = 0;
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &w.coils.coils[k];
        if (!c->active) continue;
        coils++;
        for (int s = c->first; s < c->first + c->count; s++) CHECK(w.coils.segs[s].row == tune.coil_entry_row);
    }
    CHECK(coils == 1);
    /* Invulnerable: touching a segment costs nothing. */
    head_onto_pruner();
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.pruner.alive);
    /* The last life: game over, and FIRE plays again after the delay. */
    w.lives = 1;
    w.pruner.invuln = 0.0f;
    head_onto_pruner();
    bool over = false;
    for (int t = 0; t < 300 && w.phase != PHASE_GAME_OVER; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        over = over || saw_event(&w, EVT_GAME_OVER, -1);
    }
    CHECK(w.phase == PHASE_GAME_OVER && over && w.lives == 0);
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_GAME_OVER);          /* too soon: FIRE is ignored */
    fake_input(&in, false, 0.0f);
    run_ticks(&w, &in, (int)(tune.game_over_input_delay * (float)GAME_TICK_RATE) + 2);
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.score == 0 && w.lives == NORMAL_LIVES);
}

static void test_wave_clear_and_next(void)
{
    to_playing(31);
    grid_clear(&w.grid);   /* no lumen to harvest: this test is about the wave bonus alone */
    /* Shoot every segment (as the rules would), then the wave is cleared. */
    for (int i = 0; i < COIL_SEG_MAX; i++) coil_shoot(&w.coils, i);
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_WAVE_CLEAR && saw_event(&w, EVT_WAVE_CLEARED, -1));
    CHECK(w.score == tune.wave_clear_bonus);
    run_ticks(&w, &in, (int)(tune.wave_clear_time * (float)GAME_TICK_RATE) + 2);
    CHECK(w.wave == 2 && w.phase == PHASE_WAVE_INTRO);
    /* Later waves bring more and longer Coils, up to the limits. */
    CHECK(world_wave_coils(1) == 1 && world_wave_coils(1 + tune.coil_waves_per_extra) == 2);
    CHECK(world_wave_coils(999) == tune.coil_count_max);
    CHECK(world_wave_coil_length(2) == tune.coil_length_base + tune.coil_length_per_wave);
    CHECK(world_wave_coil_length(999) == tune.coil_length_max);
}

/* A bloom bursts when destroyed: the crystals around it take a hit, a
 * bloom beside it bursts too (a chain), and Coil segments close by go. */
static void test_bloom_chain(void)
{
    to_playing(41);
    grid_clear(&w.grid);
    int col, row;
    grid_cell_at(w.pruner.pos, &col, &row);
    int br = row - 6;
    grid_set(&w.grid, col, br, CELL_BLOOM);
    grid_set(&w.grid, col + 1, br, CELL_BLOOM);      /* a neighbour bloom: it will chain */
    grid_set(&w.grid, col + 2, br, CELL_CRYSTAL);    /* next to the SECOND bloom only */
    grid_set(&w.grid, col + 4, br, CELL_CRYSTAL);    /* out of reach */
    w.grid.hp[br][col] = 1;                          /* one shot destroys the first bloom */
    w.grid.hp[br][col + 1] = 1;                      /* ...and its burst destroys the second */
    /* Park the Coil's head right above the first bloom. */
    int before = coil_segments_alive(&w.coils);
    CoilSegment *h = &w.coils.segs[w.coils.coils[0].first];
    h->col = h->prev_col = col;
    h->row = h->prev_row = br - 1;
    w.coils.steps_per_second = 0.0f;
    int bursts = 0;
    for (int t = 0; t < 40 && bursts == 0; t++) {
        fake_input(&in, true, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        for (int i = 0; i < w.events.count; i++) bursts += w.events.items[i].type == EVT_BLOOM_BURST;
    }
    CHECK(bursts == 2);                                             /* both blooms went, in one tick */
    CHECK(w.grid.cells[br][col] == CELL_EMPTY && w.grid.cells[br][col + 1] == CELL_EMPTY);
    CHECK(w.grid.hp[br][col + 2] == tune.crystal_hp - 1);           /* chipped by the second burst */
    CHECK(w.grid.hp[br][col + 4] == tune.crystal_hp);               /* untouched */
    CHECK(coil_segments_alive(&w.coils) == before - 1);             /* the head was caught in it */
    CHECK(!grid_has_crystal(&w.grid, col, br - 1));                 /* and a burst segment leaves no crystal */
}

/* Lumen crystals still standing when a wave is cleared are harvested. */
static void test_harvest(void)
{
    to_playing(51);
    grid_clear(&w.grid);
    grid_set(&w.grid, 3, 5, CELL_LUMEN);
    grid_set(&w.grid, 9, 8, CELL_LUMEN);
    grid_set(&w.grid, 12, 8, CELL_CRYSTAL);          /* plain ones aren't harvested */
    for (int i = 0; i < COIL_SEG_MAX; i++) coil_shoot(&w.coils, i);
    int score = w.score;
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_WAVE_CLEAR && saw_event(&w, EVT_HARVEST, 2) && w.harvest == 2);
    CHECK(w.score == score + tune.wave_clear_bonus + 2 * tune.score_lumen);
    CHECK(grid_count_kind(&w.grid, CELL_LUMEN) == 2);                /* they stay for the next wave */
}

/* The bug the author saw: shooting a segment in a cell the Pruner's edge
 * overlaps grew a crystal on top of it and froze it in place. */
static void test_close_kill_never_traps(void)
{
    to_playing(55);
    grid_clear(&w.grid);
    w.coils.steps_per_second = 0.0f;
    w.pruner.invuln = 5.0f;
    const int col = 20, row = grid_root_row() + 2;
    /* Near the TOP of its cell: its square pokes 3 px into the cell above. */
    w.pruner.pos = w.pruner.prev_pos = vec2(grid_cell_center(col, row).x, (float)row * GRID_CELL + tune.pruner_size * 0.5f - 3.0f);
    CoilSegment *h = &w.coils.segs[w.coils.coils[0].first];
    h->col = h->prev_col = col;
    h->row = h->prev_row = row - 1;
    int alive = coil_segments_alive(&w.coils);
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(coil_segments_alive(&w.coils) == alive - 1);    /* shot point-blank */
    CHECK(!grid_has_crystal(&w.grid, col, row - 1));      /* no crystal on the Pruner */
    /* And even if one were there, it could still move out. */
    grid_set_crystal(&w.grid, col, row - 1);
    float x0 = w.pruner.pos.x;
    for (int t = 0; t < 10; t++) {
        fake_input(&in, false, 1.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    CHECK(w.pruner.pos.x > x0 + 10.0f);
}

/* A very fast shot (it crosses several cells a tick) still can't skip over a
 * crystal: it looks for hits along its whole path. */
static void test_fast_shot_never_skips(void)
{
    to_playing(56);
    grid_clear(&w.grid);
    w.coils.steps_per_second = 0.0f;
    for (int k = 0; k < COIL_MAX; k++) w.coils.coils[k].active = false;   /* no segments in the way */
    float saved = tune.shot_speed;
    tune.shot_speed = 8000.0f;                       /* 133 px, over three cells, a tick */
    int col, row;
    grid_cell_at(w.pruner.pos, &col, &row);
    grid_set_crystal(&w.grid, col, row - 6);
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    run_ticks(&w, &in, 4);
    CHECK(w.grid.hp[row - 6][col] == tune.crystal_hp - 1);
    tune.shot_speed = saved;
}

/* The bug the author saw: crystals in the bottom rows, which the Pruner can't
 * get under, could never be destroyed. None may grow there: not in the
 * starting field, not from shot segments, not from the Rootline. */
static bool nothing_too_low(const World *wp)
{
    for (int row = pruner_lowest_shootable_row() + 1; row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) {
            if (wp->grid.cells[row][col] != CELL_EMPTY) return false;
        }
    }
    return true;
}

static void test_nothing_grows_too_low(void)
{
    CHECK(pruner_lowest_shootable_row() < GRID_ROWS - 1);
    /* A Pruner as low as it goes has its top edge below that row: it can shoot it. */
    for (Uint64 seed = 1; seed <= 20; seed++) {
        start_game(&w, seed, DIFFICULTY_NORMAL);
        CHECK(nothing_too_low(&w));
    }
    /* Five minutes of the bot (which hugs the bottom, so Coils bounce and are
     * shot down there all the time), with infinite lives. */
    world_cheat_set_infinite_lives(&w, true);
    SDL_memset(&in, 0, sizeof in);
    bool ok = true;
    for (int t = 0; t < 5 * 60 * GAME_TICK_RATE; t++) {
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
        if (t % 30 == 0) ok = ok && nothing_too_low(&w);
    }
    CHECK(ok && w.wave > 2);
}

/* A new game's field keeps to the rows crystals may grow in, with a
 * sensible number of them. */
static void test_starting_field(void)
{
    const int cells = GRID_COLS * (grid_root_row() - tune.coil_entry_row - 1);
    for (Uint64 seed = 1; seed <= 10; seed++) {
        Rng rng;
        rng_seed(&rng, seed, 3u);
        layout_grow(&g, &rng);
        int above = grid_count_crystals(&g, 0, grid_root_row() - 1);
        CHECK(grid_count_crystals(&g, 0, tune.coil_entry_row) == 0);                         /* the entry row stays open */
        CHECK(grid_count_crystals(&g, pruner_lowest_shootable_row() + 1, GRID_ROWS - 1) == 0);
        CHECK(above > cells / 50 && above < cells / 4);
    }
}

/* A new wave, as in the classic games: the field is EXACTLY as it was
 * (crystals, damage), only the palette changes (never the same twice). */
static void test_new_wave_keeps_the_field(void)
{
    start_game(&w, 61, DIFFICULTY_NORMAL);
    CHECK(w.palette == 0);
    grid_set(&w.grid, 30, 12, CELL_CRYSTAL);
    w.grid.hp[12][30] = 1;                            /* damaged */
    static Grid before;
    before = w.grid;
    int palette = w.palette;
    world_cheat_skip_wave(&w);
    CHECK(w.wave == 2 && w.palette != palette);
    CHECK(SDL_memcmp(w.grid.cells, before.cells, sizeof before.cells) == 0);
    CHECK(SDL_memcmp(w.grid.hp, before.hp, sizeof before.hp) == 0);
    for (int i = 0; i < 20; i++) {                    /* never the same palette twice in a row */
        palette = w.palette;
        world_cheat_skip_wave(&w);
        CHECK(w.palette != palette);
        CHECK(w.palette_from == palette);             /* ...and the colours crossfade from the last one */
    }
}

/* Groves: every tune.wyrm_every waves the next one, round and round; a
 * wave takes one of its grove's palettes, a guardian wave the grove's own. */
static void test_groves(void)
{
    const int per = tune.wyrm_every;
    CHECK(grove_for_wave(1) == 0 && grove_for_wave(per) == 0 && grove_for_wave(per + 1) == 1);
    CHECK(grove_for_wave(per * GROVE_COUNT) == GROVE_COUNT - 1 && grove_for_wave(per * GROVE_COUNT + 1) == 0);
    start_game(&w, 62, DIFFICULTY_NORMAL);
    while (w.wave < per * 2 + 2) {
        world_cheat_skip_wave(&w);
        const Grove *grove = grove_get(w.grove);
        bool in_set = false;
        for (int i = 0; i < grove->palette_count; i++) in_set = in_set || grove->palettes[i] == w.palette;
        CHECK(w.grove == grove_for_wave(w.wave) && in_set);
        if (w.guardian) CHECK(w.palette == grove->palettes[0]);
    }
    CHECK(w.grove == 2 && w.grove_from == 2);
}

/* The crossfade's ends are exactly the two palettes, and the original
 * (Glasswood) crystal sprite's share follows the 'original' flags. */
static void test_palette_mix(void)
{
    const Palette *a = palette_get(0), *b = palette_get(3);
    Palette start = palette_mix(0, 3, 0.0f), end = palette_mix(0, 3, 1.0f), mid = palette_mix(0, 3, 0.5f);
    CHECK(start.crystal.r == a->crystal.r && start.root.b == a->root.b);
    CHECK(end.crystal.r == b->crystal.r && end.lattice.g == b->lattice.g);
    CHECK(SDL_fabsf(mid.inner.g - (a->inner.g + b->inner.g) * 0.5f) < 1e-5f);
    CHECK(palette_original_share(0, 3, 0.0f) == 1.0f && palette_original_share(0, 3, 1.0f) == 0.0f);
    CHECK(palette_original_share(2, 3, 0.5f) == 0.0f);   /* neither is Glasswood's */
    CHECK(palette_mix(0, 3, 7.0f).crystal.b == b->crystal.b);   /* k past the end is clamped */
}

/* A Coil head beside a lumen dims it, and a dimmed lumen pays nothing. */
static void test_lumen_dims(void)
{
    to_playing(52);
    grid_clear(&w.grid);
    w.coils.steps_per_second = 0.0f;                  /* hold the Coils still */
    CoilSegment *h = &w.coils.segs[w.coils.coils[0].first];
    h->col = h->prev_col = 10;                          /* (it may still be outside the field) */
    h->row = h->prev_row = 8;
    grid_set(&w.grid, 10, 9, CELL_LUMEN);               /* right under the head */
    grid_set(&w.grid, 20, 15, CELL_LUMEN);              /* far away */
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(saw_event(&w, EVT_LUMEN_DIMMED, -1) && grid_count_bright_lumens(&w.grid) == 1);
    for (int i = 0; i < COIL_SEG_MAX; i++) coil_shoot(&w.coils, i);
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_WAVE_CLEAR && w.harvest == 1);   /* only the bright one */
}

/* Breaking crystals charges the lance; a fresh FIRE press releases it: every
 * segment and crystal in the Pruner's column goes, and the charge is spent. */
static void test_lance(void)
{
    to_playing(53);
    grid_clear(&w.grid);
    w.coils.steps_per_second = 0.0f;
    int col, row;
    grid_cell_at(w.pruner.pos, &col, &row);
    grid_set(&w.grid, col, 6, CELL_CRYSTAL);
    grid_set(&w.grid, col, 16, CELL_CRYSTAL);
    CoilSegment *h = &w.coils.segs[w.coils.coils[0].first];
    h->col = h->prev_col = col;
    h->row = h->prev_row = 10;
    int alive = coil_segments_alive(&w.coils);
    w.lance_charge = tune.lance_crystals - 1;
    w.grid.hp[16][col] = 1;                          /* one shot breaks it: the charge is full */
    bool ready = false;
    for (int t = 0; t < 60 && !ready; t++) {
        fake_input(&in, (t % 2) == 0, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        ready = saw_event(&w, EVT_LANCE_READY, -1);
    }
    CHECK(ready && w.lance_charge == tune.lance_crystals);
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    fake_input(&in, true, 0.0f);                     /* a fresh press */
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(saw_event(&w, EVT_LANCE_FIRED, -1));
    CHECK(coil_segments_alive(&w.coils) < alive && !grid_has_crystal(&w.grid, col, 10));   /* cleanly: no crystal left */
    CHECK(!grid_has_crystal(&w.grid, col, 6) && w.lance_charge == 0);
}

/* The slip dash: fast, untouchable while it lasts, then a cooldown. */
static void test_dash(void)
{
    to_playing(54);
    w.coils.steps_per_second = 0.0f;
    grid_clear(&w.grid);
    float x0 = w.pruner.pos.x;
    fake_input(&in, false, 1.0f);
    in.down[ACTION_DASH] = in.pressed[ACTION_DASH] = true;
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.pruner.dash_time > 0.0f && saw_event(&w, EVT_DASHED, -1));
    CHECK(w.pruner.pos.x - x0 > tune.pruner_speed * GAME_TICK_DT * 1.5f);
    head_onto_pruner();
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.pruner.alive);                           /* it slipped through */
    run_ticks(&w, &in, (int)(tune.dash_duration * (float)GAME_TICK_RATE) + 2);
    fake_input(&in, false, 0.0f);
    in.down[ACTION_DASH] = in.pressed[ACTION_DASH] = true;
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.pruner.dash_time <= 0.0f);               /* still cooling down: no second dash */
    head_onto_pruner();
    fake_input(&in, false, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(!w.pruner.alive);
}

/* The same seed and inputs always play the same game. */
static void test_determinism(void)
{
    static World a, b;
    Input ia, ib;
    SDL_memset(&ia, 0, sizeof ia);
    SDL_memset(&ib, 0, sizeof ib);
    start_game(&a, 777, DIFFICULTY_HARD);
    start_game(&b, 777, DIFFICULTY_HARD);
    for (int t = 0; t < 60 * 60; t++) {
        fake_input(&ia, (t % 9) < 4, ((t / 70) % 2) ? 1.0f : -1.0f);
        fake_input(&ib, (t % 9) < 4, ((t / 70) % 2) ? 1.0f : -1.0f);
        world_update(&a, &ia, GAME_TICK_DT);
        world_update(&b, &ib, GAME_TICK_DT);
    }
    CHECK(a.score == b.score && a.wave == b.wave && a.lives == b.lives);
    CHECK(SDL_memcmp(a.grid.cells, b.grid.cells, sizeof a.grid.cells) == 0);
    CHECK(coil_segments_alive(&a.coils) == coil_segments_alive(&b.coils));
    CHECK(a.score > 0);   /* the scripted player did hit things */
}

int main(void)
{
    test_enters_and_follows();
    test_turns_at_crystal_and_edge();
    test_entry_cell_blocked();
    test_turns_early();
    test_never_circles();
    test_stays_in_root_zone();
    test_own_speed();
    test_split();
    test_pool_limits();
    test_shot_cuts_coil();
    test_shot_chips_crystal();
    test_pruner_stays_in_root_zone();
    test_coil_kills_and_game_over();
    test_wave_clear_and_next();
    test_bloom_chain();
    test_close_kill_never_traps();
    test_nothing_grows_too_low();
    test_fast_shot_never_skips();
    test_starting_field();
    test_new_wave_keeps_the_field();
    test_palette_mix();
    test_groves();
    test_lumen_dims();
    test_lance();
    test_dash();
    test_harvest();
    test_determinism();
    return test_finish();
}
