/* =============================================================================
 * tests/test_bosses.c: the four guardians that aren't Coils: the Bloom
 * Matriarch, the Abyss Lantern, Tanglewood and the Blight Heart
 * (game/world_bosses.c and the world_boss_*.c files), and each grove's music
 * (The Lattice Wyrm and the Harvest Run are in test_guardian.c.)
 * ============================================================================= */

#include "test_common.h"
#include "game/tuning.h"
#include "game/world_internal.h"
#include "core/app.h"   /* app_music_for_world, app_music_wanted */

static World w;
static Input in;

/* A game at the first tick of PLAYING the guardian wave of 'kind', with an
 * empty field and nothing coming by itself (no Coil for a long time), so
 * each test places exactly what it needs. The guardian hasn't ticked yet. */
static void to_boss(Uint64 seed, GuardianKind kind)
{
    start_game(&w, seed, DIFFICULTY_NORMAL);
    SDL_memset(&in, 0, sizeof in);
    while (!(w.guardian && w.boss.kind == kind)) world_cheat_skip_wave(&w);
    for (int t = 0; t < 600 && w.phase != PHASE_PLAYING; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    w.coils.steps_per_second = 0.0f;
    w.boss.coil_timer = 1.0e6f;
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

/* Runs up to 'max' ticks until the weak point is open (or closed). */
static void run_until_open(bool open, int max)
{
    for (int t = 0; t < max && w.boss.open != open; t++) run(1);
}

static int ticks_of(float seconds)
{
    return (int)(seconds * (float)GAME_TICK_RATE) + 2;
}

static int seeds_flying(void)
{
    int n = 0;
    for (int i = 0; i < BOSS_SEED_MAX; i++) n += w.boss.seeds[i].active;
    return n;
}

static int vines_growing(void)
{
    int n = 0;
    for (int i = 0; i < BOSS_VINE_MAX; i++) n += w.boss.vines[i].active;
    return n;
}

/* Runs until Tanglewood has started a vine (at most 'max' ticks); true if
 * the tick it started on said so. */
static bool run_until_vine(int max)
{
    for (int t = 0; t < max && vines_growing() == 0; t++) run(1);
    return saw_event(&w, EVT_GUARDIAN_ATTACK, BOSS_ATTACK_VINE);
}

static BossVine *first_vine(void)
{
    for (int i = 0; i < BOSS_VINE_MAX; i++) {
        if (w.boss.vines[i].active) return &w.boss.vines[i];
    }
    return NULL;
}

static int blighted(void)
{
    int n = 0;
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) n += w.grid.blight[r][c];
    }
    return n;
}

/* Each grove's guardian wave has its own guardian, with its health, its
 * name, its own music, and an arrival event on its first tick. */
static void test_each_grove_has_its_guardian(void)
{
    for (int kind = GUARDIAN_MATRIARCH; kind < GUARDIAN_COUNT; kind++) {
        to_boss(300 + (Uint64)kind, (GuardianKind)kind);
        CHECK(w.wave == tune.wyrm_every * (kind + 1) && w.grove == kind);
        CHECK(guardian_kind_for_wave(w.wave) == (GuardianKind)kind);
        CHECK(w.boss.alive && guardians_alive(&w) && w.spawn_count == 0 && coil_segments_alive(&w.coils) == 0);
        CHECK(w.boss.hp == tune.boss_hp[BOSS_COLUMN(kind)] && w.boss.hp_max == w.boss.hp && w.boss.phase == 0);
        int phase = -1;
        CHECK(world_guardian_health(&w, &phase) == 1.0f && phase == 0);
        CHECK(world_guardian_name(&w) != NULL && world_guardian_hint(&w) != NULL && strcmp(world_guardian_name(&w), "THE LATTICE WYRM") != 0);
        CHECK(app_music_for_world(&w) == (MusicId)(MUSIC_GUARDIAN_FIRST + kind));
        run(1);
        CHECK(saw_event(&w, EVT_GUARDIAN_ARRIVED, kind));
        run(1);
        CHECK(!saw_event(&w, EVT_GUARDIAN_ARRIVED, -1));   /* once */
    }
    /* Glasswood keeps the Wyrm: a Coil from the wave's schedule, no Boss. */
    start_game(&w, 299, DIFFICULTY_NORMAL);
    while (!w.guardian) world_cheat_skip_wave(&w);
    CHECK(w.boss.kind == GUARDIAN_WYRM && !w.boss.alive && !guardians_alive(&w) && w.spawn_count == 1 && w.spawns[0].wyrm);
    CHECK(strcmp(world_guardian_name(&w), "THE LATTICE WYRM") == 0);
}

/* The Matriarch's petals: shut, shots glance off; open, the heart is hurt
 * and a shot between the petals flies on; closing throws the volley. */
static void test_matriarch_petals(void)
{
    to_boss(310, GUARDIAN_MATRIARCH);
    run(1);
    const int hp = w.boss.hp;
    CHECK(!w.boss.open);
    CHECK(bosses_shot(&w, w.boss.pos) && w.boss.hp == hp);                 /* shut: it glances off */
    CHECK(bosses_shot(&w, vec2(w.boss.pos.x + tune.matriarch_shield_radius - 4.0f, w.boss.pos.y)) && w.boss.hp == hp);
    CHECK(!bosses_shot(&w, vec2(w.boss.pos.x + tune.matriarch_shield_radius + 20.0f, w.boss.pos.y)));
    run_until_open(true, ticks_of(tune.matriarch_closed_time[0]));
    CHECK(w.boss.open && saw_event(&w, EVT_GUARDIAN_OPENED, GUARDIAN_MATRIARCH));
    CHECK(bosses_shot(&w, w.boss.pos) && w.boss.hp == hp - 1);             /* open: the heart is hurt */
    /* Between the spread petals: nothing there to stop a shot. */
    CHECK(!bosses_shot(&w, vec2(w.boss.pos.x + tune.matriarch_core_radius + 10.0f, w.boss.pos.y)) && w.boss.hp == hp - 1);
    CHECK(seeds_flying() == 0);
    run_until_open(false, ticks_of(tune.matriarch_open_time[0]));
    CHECK(!w.boss.open && saw_event(&w, EVT_GUARDIAN_CLOSED, -1) && saw_event(&w, EVT_GUARDIAN_ATTACK, BOSS_ATTACK_VOLLEY));
    CHECK(seeds_flying() == tune.matriarch_volley[0]);
    /* It sways, but never off its side of the field. */
    CHECK(SDL_fabsf(w.boss.pos.x - (float)GAME_WIDTH * 0.5f) <= tune.matriarch_sway + 0.5f);
}

/* A seed sprouts into a BLOOM where it lands; one shot on the way doesn't. */
static void test_matriarch_seeds(void)
{
    to_boss(311, GUARDIAN_MATRIARCH);
    run(1);
    run_until_open(true, ticks_of(tune.matriarch_closed_time[0]));
    run_until_open(false, ticks_of(tune.matriarch_open_time[0]));
    CHECK(seeds_flying() > 0);
    /* They all leave from the flower, so a shot there takes the FIRST one;
     * the second is the one we follow to the ground. */
    const BossSeed *s = &w.boss.seeds[1];
    const int col = s->col, row = s->row;
    CHECK(w.boss.seeds[0].active && row > tune.coil_entry_row && row < grid_root_row());
    int score = w.score;
    CHECK(bosses_shot(&w, w.boss.seeds[0].pos) && !w.boss.seeds[0].active);   /* one is shot */
    CHECK(w.score == score + tune.score_seed && saw_event(&w, EVT_SEED_SHOT, -1));
    const int left = seeds_flying();
    CHECK(left == tune.matriarch_volley[0] - 1);
    run(ticks_of(1400.0f / tune.matriarch_seed_speed));   /* long enough for any seed to arrive */
    CHECK(seeds_flying() == 0);
    if (left > 0 && tune.matriarch_volley[0] > 1) CHECK(w.grid.cells[row][col] == CELL_BLOOM);
    CHECK(grid_count_kind(&w.grid, CELL_BLOOM) >= 1 && grid_count_kind(&w.grid, CELL_BLOOM) <= left);
}

/* A real shot from the Pruner, straight up under the open flower, hurts it. */
static void test_matriarch_real_shot(void)
{
    to_boss(312, GUARDIAN_MATRIARCH);
    run(1);
    run_until_open(true, ticks_of(tune.matriarch_closed_time[0]));
    const int hp = w.boss.hp;
    w.pruner.pos.x = w.pruner.prev_pos.x = w.boss.pos.x;
    for (int t = 0; t < 40; t++) {
        fake_input(&in, true, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    CHECK(w.boss.hp < hp && w.boss.flash >= 0.0f);
}

/* The Lantern: the dark comes on; the lit lure is the weak point; enough
 * hits and it hides (nothing hurts it), warns, and pulls rows of the field. */
static void test_lantern_dark_and_hiding(void)
{
    to_boss(320, GUARDIAN_LANTERN);
    run(1);
    CHECK(w.boss.open && w.boss.dark > 0.0f && w.boss.dark < tune.lantern_dark[0]);
    run(ticks_of(tune.lantern_dark[0] / tune.lantern_dark_rate));
    CHECK(SDL_fabsf(w.boss.dark - tune.lantern_dark[0]) < 0.02f);          /* as dark as its phase says */
    CHECK(!bosses_shot(&w, w.boss.pos));                                   /* the body stops nothing */
    const int hp = w.boss.hp;
    for (int i = 0; i < tune.lantern_hide_hits[0]; i++) CHECK(bosses_shot(&w, w.boss.weak));
    CHECK(w.boss.hp == hp - tune.lantern_hide_hits[0]);
    /* Crystals in the rows it will pull, to see them move. */
    run(1);
    CHECK(!w.boss.open && saw_event(&w, EVT_GUARDIAN_CLOSED, -1) && saw_event(&w, EVT_GUARDIAN_ATTACK, BOSS_ATTACK_PULL_WARN));
    CHECK(w.boss.pull_warn > 0.0f && (w.boss.pull_dir == 1 || w.boss.pull_dir == -1));
    CHECK(w.boss.pull_row > tune.coil_entry_row && w.boss.pull_row + tune.lantern_pull_rows <= grid_root_row());
    CHECK(!bosses_shot(&w, w.boss.weak) && w.boss.hp == hp - tune.lantern_hide_hits[0]);   /* hidden: no lure to hit */
    float aim = 0.0f;
    CHECK(!world_guardian_aim(&w, &aim));
    const int row = w.boss.pull_row, by = w.boss.pull_dir * tune.lantern_pull_cells[0];
    grid_clear(&w.grid);
    grid_set(&w.grid, 20, row, CELL_LUMEN);
    w.grid.hp[row][20] = 2;
    grid_set(&w.grid, by > 0 ? GRID_COLS - 1 : 0, row, CELL_CRYSTAL);      /* this one is pushed off the edge */
    grid_set(&w.grid, 20, grid_root_row(), CELL_CRYSTAL);                  /* the root zone never moves */
    run(ticks_of(tune.lantern_pull_warn));
    CHECK(w.grid.cells[row][20] == CELL_EMPTY && w.grid.cells[row][20 + by] == CELL_LUMEN && w.grid.hp[row][20 + by] == 2);
    CHECK(grid_count_crystals(&w.grid, row, row) == 1);
    CHECK(w.grid.cells[grid_root_row()][20] == CELL_CRYSTAL);
    CHECK(w.boss.dark > tune.lantern_dark[0]);                             /* darker still while it hides */
    run_until_open(true, ticks_of(tune.lantern_hide_time[0]));
    CHECK(w.boss.open && w.boss.lure_hits == 0 && world_guardian_aim(&w, &aim) && aim == w.boss.weak.x);
    /* Left alone, it hides again by itself after lantern_lit_time. */
    run_until_open(false, ticks_of(tune.lantern_lit_time));
    CHECK(!w.boss.open);
}

/* Tanglewood's vines: they grow a cell at a time and eat crystals; shots
 * pass the stem; the root takes hits; a cut opens the core and sinks it. */
static void test_tanglewood_vines(void)
{
    to_boss(330, GUARDIAN_TANGLEWOOD);
    CHECK(run_until_vine(ticks_of(tune.tangle_vine_gap[0])) && vines_growing() == 1);
    BossVine *v = first_vine();
    CHECK(v != NULL && v->length == 0 && v->hits == tune.tangle_root_hits[0]);
    if (v == NULL) return;
    const int top = tune.coil_entry_row + 1, col = v->col;
    grid_set(&w.grid, col, top + 2, CELL_THORN);                           /* in its way */
    w.boss.attack_timer = 1.0e6f;                                          /* no second vine during this test */
    run(ticks_of(tune.tangle_grow_time[0] * 2.0f));
    CHECK(v->length == 2 && w.grid.cells[top + 2][col] == CELL_EMPTY);     /* it ate the crystal, even a thorn */
    const int hp = w.boss.hp;
    CHECK(bosses_shot(&w, w.boss.pos) && w.boss.hp == hp && !w.boss.open); /* wound tight: it glances off */
    CHECK(!bosses_shot(&w, grid_cell_center(col, top + 1)));               /* the stem lets shots through */
    const Vec2 node = grid_cell_center(col, top);
    for (int i = 1; i < tune.tangle_root_hits[0]; i++) CHECK(bosses_shot(&w, node) && v->active);
    int score = w.score;
    CHECK(bosses_shot(&w, node) && !v->active && w.boss.vines_cut == 1);
    CHECK(w.score == score + tune.score_vine && w.boss.open && w.boss.state_time == tune.tangle_open_time);
    CHECK(bosses_shot(&w, w.boss.pos) && w.boss.hp == hp - 1);             /* recoiling: it can be hurt */
    const float y = w.boss.pos.y;
    run(ticks_of(tune.tangle_open_time));
    CHECK(!w.boss.open && w.boss.pos.y > y + GRID_CELL * 0.9f && w.boss.pos.y <= tune.tangle_y + GRID_CELL + 0.5f);   /* a row lower */
    float aim = 0.0f;
    CHECK(!world_guardian_aim(&w, &aim));                                  /* shut and no vine: nothing to aim at */
}

/* A vine that reaches the root zone takes root: thorns across the zone's
 * top row, no life lost, and the vine is gone. The lance cuts a root at once. */
static void test_tanglewood_takes_root(void)
{
    to_boss(331, GUARDIAN_TANGLEWOOD);
    run_until_vine(ticks_of(tune.tangle_vine_gap[0]));
    BossVine *v = first_vine();
    CHECK(v != NULL);
    if (v == NULL) return;
    w.boss.attack_timer = 1.0e6f;
    const int col = v->col, lives = w.lives, top = tune.coil_entry_row + 1;
    w.pruner.pos.x = w.pruner.prev_pos.x = col < GRID_COLS / 2 ? 1700.0f : 220.0f;   /* well away from its lane */
    v->length = grid_root_row() - top - 2;                                  /* nearly there */
    float aim = 0.0f;
    CHECK(world_guardian_aim(&w, &aim) && aim == grid_cell_center(col, top).x);
    run(ticks_of(tune.tangle_grow_time[0] * 2.0f));
    CHECK(!v->active && w.lives == lives && w.boss.vines_cut == 0 && !w.boss.open);
    CHECK(grid_count_kind(&w.grid, CELL_THORN) == tune.tangle_thorns);
    CHECK(tune.tangle_thorns == 0 || w.grid.cells[grid_root_row()][col] == CELL_THORN);
    CHECK(grid_count_crystals(&w.grid, grid_root_row() + 1, GRID_ROWS - 1) == 0);   /* only the top row of the zone */
    /* The lance: every root in its beam, and health off the core, shut or not. */
    w.boss.attack_timer = 0.0f;
    run(2);
    v = first_vine();
    CHECK(v != NULL);
    if (v == NULL) return;
    const int hp = w.boss.hp;
    bosses_lance(&w, grid_cell_center(v->col, 0).x, tune.lance_half_width);
    CHECK(!v->active && w.boss.vines_cut == 1 && saw_event(&w, EVT_VINE_CUT, 1));
    bosses_lance(&w, w.boss.pos.x, tune.lance_half_width);
    CHECK(w.boss.hp == hp - tune.boss_lance_damage);
}

/* The Heart: shut until its rings are healed, from the outside in. */
static void test_heart_rings(void)
{
    to_boss(340, GUARDIAN_HEART);
    run(1);                                                                 /* its first pulse */
    CHECK(saw_event(&w, EVT_GUARDIAN_ATTACK, BOSS_ATTACK_PULSE));
    CHECK(blighted() == tune.heart_pulse_count[0] && w.boss.ring == 0);
    int hc = 0, hr = 0;
    grid_cell_at(w.boss.pos, &hc, &hr);
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            if (w.grid.blight[r][c]) CHECK(boss_heart_in_ring(&w, c, r) && r >= hr && r < grid_root_row());   /* all in the outer ring */
        }
    }
    const int hp = w.boss.hp;
    CHECK(bosses_shot(&w, w.boss.pos) && w.boss.hp == hp && !w.boss.open);  /* shut */
    w.boss.attack_timer = 1.0e6f;                                           /* no more pulses: the test places its own blight */
    for (int ring = 0; ring < tune.heart_rings; ring++) {
        CHECK(w.boss.ring == ring && !w.boss.open);
        /* Blight straight under the heart, in the middle of this ring's band, two cells apart
         * (so one shot cleanses one): 'need' of them heal the ring. */
        const float mid = tune.heart_ring_first + ((float)(tune.heart_rings - 1 - ring) + 0.5f) * tune.heart_ring_width;
        grid_clear(&w.grid);
        const int need = tune.heart_cleanse_need[0];
        int placed = 0;
        for (int c = 0; c < GRID_COLS && placed < need; c += 2) {
            const int r = hr + (int)SDL_sqrtf(SDL_max(0.0f, mid * mid - (float)((c - hc) * (c - hc))));
            if (!boss_heart_in_ring(&w, c, r) || !blight_seed(&w, c, r)) continue;
            placed++;
            if (placed < need) { CHECK(blight_shot(&w, c, r) && w.boss.ring == ring && w.boss.ring_cleansed == placed); }
            else               { CHECK(blight_shot(&w, c, r) && saw_event(&w, EVT_RING_HEALED, ring)); }
        }
        CHECK(placed == need);
    }
    CHECK(w.boss.open && w.boss.ring == tune.heart_rings);
    CHECK(bosses_shot(&w, w.boss.pos) && w.boss.hp == hp - 1);              /* open: shots count */
    run(ticks_of(tune.heart_open_time));
    CHECK(!w.boss.open && w.boss.ring == 0 && w.boss.ring_cleansed == 0);   /* shut: the rings begin again */
    /* Blight outside the active ring doesn't count. */
    grid_clear(&w.grid);
    CHECK(blight_seed(&w, hc, hr + (int)tune.heart_ring_first + 1) && blight_shot(&w, hc, hr + (int)tune.heart_ring_first + 1));
    CHECK(w.boss.ring_cleansed == 0);
}

/* Health, the three phases, and the end: the Coils shatter, the bonus, the
 * capsule, the Harvest Run, then CHOOSE 1 OF 3: as after the Wyrm. */
static void test_phases_and_defeat(void)
{
    for (int kind = GUARDIAN_MATRIARCH; kind < GUARDIAN_COUNT; kind++) {
        to_boss(350 + (Uint64)kind, (GuardianKind)kind);
        run(1);
        coils_spawn(&w, 5, 1, COIL_PLAIN);
        CHECK(coil_segments_alive(&w.coils) == 5);
        int phase = 0;
        while (w.boss.hp > 1) {
            boss_damage(&w, 1, w.boss.pos);
            const float left = (float)w.boss.hp / (float)w.boss.hp_max;
            const int want = left <= tune.boss_phase_at[1] ? 2 : left <= tune.boss_phase_at[0] ? 1 : 0;
            if (want > phase) CHECK(saw_event(&w, EVT_GUARDIAN_PHASE, want));
            phase = want;
            CHECK(w.boss.phase == want && world_guardian_health(&w, NULL) == left);
        }
        CHECK(w.boss.phase == 2 && w.boss.alive && w.phase == PHASE_PLAYING);
        const int score = w.score;
        boss_damage(&w, 1, w.boss.pos);
        CHECK(!w.boss.alive && !guardians_alive(&w) && coil_segments_alive(&w.coils) == 0);   /* its Coils go with it */
        run(tune.hitstop_head + 2);
        CHECK(w.phase == PHASE_HARVEST_RUN && !w.guardian && w.score >= score + tune.boss_score_defeat[BOSS_COLUMN(kind)]);
        CHECK(app_music_for_world(&w) == (MusicId)(MUSIC_GROVE_FIRST + kind));   /* back to the grove's loop */
        bool capsule = false;
        for (int i = 0; i < CAPSULE_MAX; i++) capsule = capsule || (w.rewards.capsules[i].active && w.rewards.capsules[i].kind == CAPSULE_SURGE);   /* a guardian leaves a SURGE */
        CHECK(capsule);
        world_cheat_clear_wave(&w);                                         /* ends the run */
        run(2);
        CHECK(w.phase == PHASE_UPGRADE);
    }
}

/* The very tick it is beaten says so, for every guardian. */
static void test_defeat_event(void)
{
    to_boss(360, GUARDIAN_HEART);
    run(1);
    boss_damage(&w, w.boss.hp, w.boss.pos);
    bool seen = false;
    for (int t = 0; t < 10 && !seen; t++) {
        run(1);
        seen = saw_event(&w, EVT_GUARDIAN_DEFEATED, GUARDIAN_HEART);
        if (seen) CHECK(saw_event(&w, EVT_HARVEST_RUN_STARTED, -1) && !saw_event(&w, EVT_WYRM_DEFEATED, -1));
    }
    CHECK(seen);
}

/* A death in the fight changes nothing about the guardian. */
static void test_death_does_not_reset(void)
{
    to_boss(370, GUARDIAN_MATRIARCH);
    run(1);
    boss_damage(&w, 5, w.boss.pos);
    const int hp = w.boss.hp, lives = w.lives;
    world_kill_pruner(&w);
    CHECK(w.lives == lives - 1);
    run(ticks_of(tune.pruner_dead_time) + 5);
    CHECK(w.pruner.alive && w.phase == PHASE_PLAYING && w.guardian && w.boss.alive && w.boss.hp == hp);
}

/* It calls Coils of its type, but not while enough are about; STASIS
 * freezes the guardian itself. */
static void test_coils_and_stasis(void)
{
    to_boss(380, GUARDIAN_MATRIARCH);
    w.boss.coil_timer = 0.05f;
    run(5);
    CHECK(coil_segments_alive(&w.coils) == tune.boss_coil_length[0] && saw_event(&w, EVT_COIL_ENTERED, -1) == false);
    bool armoured = false;
    for (int k = 0; k < COIL_MAX; k++) armoured = armoured || (w.coils.coils[k].active && w.coils.coils[k].type == COIL_ARMOURED);
    CHECK(armoured);
    CHECK(w.boss.coil_timer > tune.boss_coil_gap[0] - 1.0f);
    /* At the cap, none comes. */
    while (coil_segments_alive(&w.coils) < tune.boss_coil_cap) coils_spawn(&w, 4, 1, COIL_PLAIN);
    const int alive = coil_segments_alive(&w.coils);
    w.boss.coil_timer = 0.01f;
    run(3);
    CHECK(coil_segments_alive(&w.coils) == alive);
    /* STASIS: its clock stands still, and the petals stay as they are. */
    const float time = w.boss.time, state = w.boss.state_time;
    w.rewards.stasis = 1.0f;
    run(30);
    CHECK(w.boss.time == time && w.boss.state_time == state);
    run(60);
    CHECK(w.boss.time > time);
}

/* The lance hurts a shut guardian; a Lumen Burst takes the Matriarch's
 * seeds and cuts Tanglewood's vines in its reach. */
static void test_lance_and_burst(void)
{
    to_boss(390, GUARDIAN_MATRIARCH);
    run(1);
    int hp = w.boss.hp;
    CHECK(!w.boss.open);
    bosses_lance(&w, w.boss.pos.x, tune.lance_half_width);
    CHECK(w.boss.hp == hp - tune.boss_lance_damage);
    bosses_lance(&w, w.boss.pos.x + tune.matriarch_core_radius + tune.lance_half_width + 30.0f, tune.lance_half_width);
    CHECK(w.boss.hp == hp - tune.boss_lance_damage);                        /* beside it: nothing */
    run_until_open(true, ticks_of(tune.matriarch_closed_time[0]));
    run_until_open(false, ticks_of(tune.matriarch_open_time[0]));
    CHECK(seeds_flying() > 0);
    bosses_blast(&w, w.boss.seeds[0].pos, 4000.0f);                         /* a burst that reaches everything */
    CHECK(seeds_flying() == 0 && grid_count_kind(&w.grid, CELL_BLOOM) == 0);

    to_boss(391, GUARDIAN_TANGLEWOOD);
    run_until_vine(ticks_of(tune.tangle_vine_gap[0]));
    BossVine *v = first_vine();
    CHECK(v != NULL);
    if (v == NULL) return;
    v->length = 10;
    hp = w.boss.hp;
    bosses_blast(&w, grid_cell_center(v->col, tune.coil_entry_row + 1 + 10), tune.burst_radius);
    CHECK(!v->active && w.boss.vines_cut == 1 && w.boss.open && w.boss.hp == hp);   /* the vine, not the core (out of reach) */
    /* A Seed Mine under a vine's tip cuts that vine. */
    w.boss.attack_timer = 0.0f;
    run(2);
    v = first_vine();
    CHECK(v != NULL);
    if (v == NULL) return;
    w.boss.attack_timer = 1.0e6f;
    w.rewards.mines[0] = (SeedMine){ .active = true, .life = tune.mine_life,
                                     .pos = grid_cell_center(v->col, tune.coil_entry_row + 1 + v->length + 1) };
    run(ticks_of(tune.tangle_grow_time[0]));
    CHECK(!v->active && !w.rewards.mines[0].active && w.boss.vines_cut == 2);
}

/* The dev cheats reach and end every guardian; the demo bot beats or dies,
 * it never stands there for ever. */
static void test_cheats_and_bot(void)
{
    start_game(&w, 400, DIFFICULTY_NORMAL);
    for (int kind = GUARDIAN_WYRM; kind < GUARDIAN_COUNT; kind++) {
        world_cheat_to_guardian(&w);                                        /* F11 */
        CHECK(w.guardian && w.boss.kind == kind && w.cheated);
    }
    CHECK(w.boss.kind == GUARDIAN_HEART && w.boss.alive);
    world_cheat_clear_wave(&w);                                             /* F6 */
    run(3);
    CHECK(w.phase == PHASE_HARVEST_RUN && !w.boss.alive);
    for (int kind = GUARDIAN_MATRIARCH; kind < GUARDIAN_COUNT; kind++) {
        start_game(&w, 410 + (Uint64)kind, DIFFICULTY_NORMAL);
        SDL_memset(&in, 0, sizeof in);
        while (!(w.guardian && w.boss.kind == kind)) world_cheat_skip_wave(&w);
        int t = 0;
        for (; t < 400 * GAME_TICK_RATE && w.phase != PHASE_GAME_OVER && w.phase != PHASE_HARVEST_RUN; t++) {
            demo_bot_input(&w, &in, (Uint64)t);
            world_update(&w, &in, GAME_TICK_DT);
        }
        CHECK(w.phase == PHASE_GAME_OVER || w.phase == PHASE_HARVEST_RUN);  /* the fight ended, one way or the other */
        CHECK(w.events.dropped == 0);
    }
}

/* Each grove plays its own loop and each guardian its own track; the
 * loader is asked for this grove's two, and the next grove's loop when the
 * grove is ending. The file names follow the tracks. */
static void test_music(void)
{
    CHECK(strcmp(music_track_path(MUSIC_MENU, false), "assets/music/menu.ogg") == 0);
    CHECK(strcmp(music_track_path(MUSIC_GAME, true), "assets/music/glasswood_calm.ogg") == 0);
    CHECK(strcmp(music_track_path(MUSIC_GUARDIAN, false), "assets/music/wyrm.ogg") == 0);
    CHECK(strcmp(music_track_path((MusicId)(MUSIC_GROVE_FIRST + 4), false), "assets/music/duskheart.ogg") == 0);
    CHECK(strcmp(music_track_path((MusicId)(MUSIC_GUARDIAN_FIRST + 2), true), "assets/music/abyss_lantern_calm.ogg") == 0);
    CHECK(SDL_arraysize(tune.music_gain) == MUSIC_COUNT);
    start_game(&w, 420, DIFFICULTY_NORMAL);
    for (int wave = 1; wave <= tune.wyrm_every * (GROVE_COUNT + 1); wave++) {
        while (w.wave < wave) world_cheat_skip_wave(&w);
        const int grove = w.grove;
        const MusicId now = app_music_for_world(&w);
        CHECK(now == (MusicId)((w.guardian ? MUSIC_GUARDIAN_FIRST : MUSIC_GROVE_FIRST) + grove));
        MusicId want[5];
        const int n = app_music_wanted(&w, want);
        CHECK(n == (w.guardian ? 4 : 3) && want[0] == now);
        bool has_guardian = false, has_next = false;
        for (int i = 0; i < n; i++) {
            has_guardian = has_guardian || want[i] == (MusicId)(MUSIC_GUARDIAN_FIRST + grove);
            has_next = has_next || want[i] == (MusicId)(MUSIC_GROVE_FIRST + (grove + 1) % GROVE_COUNT);
        }
        CHECK(has_guardian && has_next == w.guardian);
    }
}

/* M14 review: a guardian wave is a cleared wave too (stats and achievements count it). */
static void test_guardian_wave_counts_as_cleared(void)
{
    start_game(&w, 41, DIFFICULTY_NORMAL);
    world_cheat_to_guardian(&w);
    bool cleared = false;
    world_cheat_clear_wave(&w);
    for (int i = 0; i < 4 && !cleared; i++) {
        world_update(&w, &in, GAME_TICK_DT);
        cleared = saw_event(&w, EVT_WAVE_CLEARED, 1);
    }
    CHECK(cleared);
}

int main(void)
{
    test_guardian_wave_counts_as_cleared();
    printf("test_bosses\n");
    test_each_grove_has_its_guardian();
    test_matriarch_petals();
    test_matriarch_seeds();
    test_matriarch_real_shot();
    test_lantern_dark_and_hiding();
    test_tanglewood_vines();
    test_tanglewood_takes_root();
    test_heart_rings();
    test_phases_and_defeat();
    test_defeat_event();
    test_death_does_not_reset();
    test_coils_and_stasis();
    test_lance_and_burst();
    test_cheats_and_bot();
    test_music();
    return test_finish();
}
