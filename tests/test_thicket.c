/* =============================================================================
 * tests/test_thicket.c: the rest of the living thicket (M6) and the Coil
 * types (M7): mirror and thorn crystals, each grove's crystal mix and the
 * field transmuting at a new grove (game/grid.c, layout.c, world_shots.c),
 * the Armoured, Phase and Root Coils (game/coil.c, world_coils.c).
 * ============================================================================= */

#include "test_common.h"
#include "game/demo_bot.h"
#include "game/grove.h"
#include "game/layout.h"
#include "game/tuning.h"
#include "game/world_internal.h"

static World w;
static Input in;

/* Playing on 'wave' with an empty field, no Coils and no creature coming by
 * itself, so each test places exactly what it needs. */
static void playing_on(Uint64 seed, int wave)
{
    start_game(&w, seed, DIFFICULTY_NORMAL);
    SDL_memset(&in, 0, sizeof in);
    while (w.wave < wave) world_cheat_skip_wave(&w);
    for (int t = 0; t < 600 && w.phase != PHASE_PLAYING; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    coil_field_clear(&w.coils, 0.0f);       /* no Coils, and any the test adds stand still */
    w.spawn_next = w.spawn_count;           /* none still to come */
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

/* Puts a shot at 'from', flying 'dir', and returns it. */
static Shot *put_shot(Vec2 from, Vec2 dir)
{
    w.pruner.shots[0] = (Shot){ .pos = from, .prev_pos = from, .dir = dir, .active = true, .mirror_col = -1, .mirror_row = -1 };
    return &w.pruner.shots[0];
}

/* A shot from just under 'target', flying up. Runs until it is spent or
 * has flown past (a few ticks). True if it was spent (it hit something). */
static bool fire_at(Vec2 target)
{
    const Shot *s = put_shot(vec2(target.x, target.y + 30.0f), SHOT_UP);
    for (int t = 0; t < 4 + tune.hitstop_head && s->active; t++) {
        run(1);
        if (s->active && s->pos.y < target.y - 60.0f) return false;   /* it went through */
    }
    return !s->active;
}

/* Lays Coil 'k' out along 'row': its head in 'col', the body trailing to the left. */
static void lay_coil(int k, int col, int row)
{
    const Coil *c = &w.coils.coils[k];
    for (int i = 0; i < c->count; i++) {
        CoilSegment *s = &w.coils.segs[c->first + i];
        s->col = s->prev_col = col - i;
        s->row = s->prev_row = row;
    }
}

static int blighted(void)
{
    int n = 0;
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) n += w.grid.blight[r][c];
    }
    return n;
}

/* --- mirrors -------------------------------------------------------------- */

/* A shot that reaches a mirror's left half leaves up-left, its right half
 * up-right; the mirror isn't chipped; the shot flies on and, leaving the
 * field, is not a miss. */
static void test_mirror_reflects(void)
{
    playing_on(201, 1);
    grid_set(&w.grid, 20, 10, CELL_MIRROR);
    const Vec2 m = grid_cell_center(20, 10);
    for (int side = 0; side < 2; side++) {
        Shot *s = put_shot(vec2(m.x + (side == 0 ? -10.0f : 10.0f), m.y + 30.0f), SHOT_UP);
        run(1);
        CHECK(saw_event(&w, EVT_SHOT_REFLECTED, side));
        CHECK(s->active && s->bounced && s->dir.y < 0.0f);
        CHECK(side == 0 ? s->dir.x < 0.0f : s->dir.x > 0.0f);
        CHECK(SDL_fabsf(vec2_length(s->dir) - 1.0f) < 1e-4f);                 /* the same speed */
        CHECK(w.grid.hp[10][20] == grid_full_hp(CELL_MIRROR));                /* not chipped */
        int misses = w.wave_misses;
        bool missed = false, again = false;
        for (int t = 0; t < 120 && s->active; t++) {
            run(1);
            missed = missed || saw_event(&w, EVT_SHOT_MISSED, -1);
            again  = again || saw_event(&w, EVT_SHOT_REFLECTED, -1);
        }
        CHECK(!s->active && !missed && !again && w.wave_misses == misses);    /* left at a side or the top: no miss, one bounce */
    }
    /* A straight shot that leaves the top still is one. */
    put_shot(vec2(100.0f, 30.0f), SHOT_UP);
    run(2);
    CHECK(w.wave_misses == 1);
}

/* A reflected shot does what any shot does: chips a crystal, kills a segment. */
static void test_reflected_shot_hits(void)
{
    playing_on(202, 1);
    grid_set(&w.grid, 20, 14, CELL_MIRROR);
    const Vec2 m = grid_cell_center(20, 14);
    Shot *s = put_shot(vec2(m.x + 10.0f, m.y + 30.0f), SHOT_UP);
    run(1);
    CHECK(s->bounced && s->dir.x > 0.0f);
    /* A block of crystals across its new path, a few cells up and right. */
    int col, row;
    CHECK(grid_cell_at(vec2_add(s->pos, vec2_scale(s->dir, 170.0f)), &col, &row));
    for (int r = row - 1; r <= row + 1; r++) {
        for (int c = col - 1; c <= col + 1; c++) grid_set(&w.grid, c, r, CELL_CRYSTAL);
    }
    bool chipped = false;
    for (int t = 0; t < 20 && s->active; t++) {
        run(1);
        chipped = chipped || saw_event(&w, EVT_CRYSTAL_HIT, -1);
    }
    CHECK(chipped && !s->active);
    /* A diagonal shot aimed through a Coil segment's centre destroys it. */
    grid_clear(&w.grid);
    CHECK(coils_spawn(&w, 1, +1, COIL_PLAIN));
    lay_coil(0, 30, 8);
    const Vec2 dir = s->dir, target = grid_cell_center(30, 8);
    s = put_shot(vec2_sub(target, vec2_scale(dir, 60.0f)), dir);
    s->bounced = true;
    run(3);
    CHECK(coil_segments_alive(&w.coils) == 0 && !s->active);
}

/* Shots never break a mirror; a bloom's burst and the lance do. Never blighted. */
static void test_mirror_breaks(void)
{
    playing_on(203, 1);
    int col, row;
    grid_cell_at(w.pruner.pos, &col, &row);
    grid_set(&w.grid, col, 10, CELL_MIRROR);
    for (int i = 0; i < 10; i++) {
        put_shot(vec2(grid_cell_center(col, 10).x + 3.0f, grid_cell_center(col, 10).y + 30.0f), SHOT_UP);
        run(1);
    }
    CHECK(w.grid.cells[10][col] == CELL_MIRROR && w.grid.hp[10][col] == tune.mirror_hp);
    CHECK(!blight_infect(&w, col, 10) && blighted() == 0);
    /* A bloom beside it bursts: one hit. */
    grid_set(&w.grid, col + 1, 10, CELL_BLOOM);
    while (!grid_damage(&w.grid, col + 1, 10)) { }
    world_bloom_burst(&w, col + 1, 10);
    int after_burst = tune.mirror_hp - 1;
    CHECK(after_burst <= 0 ? !grid_has_crystal(&w.grid, col, 10) : w.grid.hp[10][col] == after_burst);
    /* The lance takes lance_crystal_damage off a fresh one. */
    grid_set(&w.grid, col, 10, CELL_MIRROR);
    w.lance_charge = tune.lance_crystals;
    run(1);
    fake_input(&in, true, 0.0f);            /* a fresh press releases it */
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(saw_event(&w, EVT_LANCE_FIRED, -1));
    int after_lance = tune.mirror_hp - tune.lance_crystal_damage;
    CHECK(after_lance <= 0 ? !grid_has_crystal(&w.grid, col, 10) : w.grid.hp[10][col] == after_lance);
}

/* --- thorns --------------------------------------------------------------- */

/* A thorn takes thorn_hp hits, never regrows, can't be blighted, and leaves
 * its square barren: nothing grows there until the next grove. */
static void test_thorn(void)
{
    playing_on(204, 1);
    grid_set(&w.grid, 12, 9, CELL_THORN);
    CHECK(w.grid.hp[9][12] == tune.thorn_hp && tune.thorn_hp > tune.crystal_hp);
    CHECK(fire_at(grid_cell_center(12, 9)) && w.grid.hp[9][12] == tune.thorn_hp - 1);      /* a shot chips it like any crystal */
    CHECK(!blight_infect(&w, 12, 9));
    run((int)(tune.crystal_regrow_seconds * 2.5f * (float)GAME_TICK_RATE));
    CHECK(w.grid.hp[9][12] == tune.thorn_hp - 1);                                           /* left alone: no regrowth */
    int hits = 1;
    while (!grid_damage(&w.grid, 12, 9)) hits++;
    CHECK(hits + 1 == tune.thorn_hp && w.grid.cells[9][12] == CELL_EMPTY && w.grid.barren[9][12]);
    grid_set(&w.grid, 12, 9, CELL_CRYSTAL);
    world_grow_crystal_at(&w, 12, 9);
    CHECK(!grid_has_crystal(&w.grid, 12, 9));                                               /* barren */
    CHECK(!grid_blocked(&w.grid, 12, 9));                                                   /* ...but open: a Coil passes */
    /* The next grove: the square may grow again. */
    while (w.grove == 0) world_cheat_skip_wave(&w);
    CHECK(!w.grid.barren[9][12]);
    grid_set(&w.grid, 12, 9, CELL_CRYSTAL);
    CHECK(grid_has_crystal(&w.grid, 12, 9));
    /* The lance takes its damage off a thorn as off any crystal. */
    playing_on(205, 1);
    int col, row;
    grid_cell_at(w.pruner.pos, &col, &row);
    grid_set(&w.grid, col, 8, CELL_THORN);
    w.lance_charge = tune.lance_crystals;
    run(1);
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.grid.hp[8][col] == tune.thorn_hp - tune.lance_crystal_damage);
}

/* --- each grove's mix ------------------------------------------------------- */

/* layout_roll_kind follows the grove's tuning row; a grown crystal is never
 * a lumen; mirrors and thorns never come in the root zone. */
static void test_grove_mix(void)
{
    enum { ROLLS = 40000 };
    Rng rng;
    rng_seed(&rng, 77, 1u);
    for (int grove = 0; grove < GROVE_COUNT; grove++) {
        int count[CELL_KIND_COUNT] = { 0 }, grown_lumens = 0, root_specials = 0;
        for (int i = 0; i < ROLLS; i++) {
            count[layout_roll_kind(&rng, grove, 8, true)]++;
            grown_lumens += layout_roll_kind(&rng, grove, 8, false) == CELL_LUMEN;
            CellKind low = layout_roll_kind(&rng, grove, GRID_ROWS - 2, true);
            root_specials += low == CELL_MIRROR || low == CELL_THORN;
        }
        const float n = (float)ROLLS, slack = 0.01f;   /* headroom for the random stream */
        CHECK(SDL_fabsf((float)count[CELL_LUMEN] / n - tune.grove_lumen_chance[grove]) < slack);
        CHECK(SDL_fabsf((float)count[CELL_BLOOM] / n - tune.grove_bloom_chance[grove]) < slack);
        CHECK(SDL_fabsf((float)count[CELL_MIRROR] / n - tune.grove_mirror_chance[grove]) < slack);
        CHECK(SDL_fabsf((float)count[CELL_THORN] / n - tune.grove_thorn_chance[grove]) < slack);
        CHECK(grown_lumens == 0 && root_specials == 0 && count[CELL_EMPTY] == 0);
    }
    /* The design's characters, whatever the exact numbers are tuned to. */
    CHECK(tune.grove_mirror_chance[0] == 0.0f && tune.grove_thorn_chance[0] == 0.0f);   /* Glasswood: plain, lumen, bloom */
    CHECK(tune.grove_bloom_chance[1] > tune.grove_bloom_chance[0]);                     /* Ember Hollow: more blooms */
    CHECK(tune.grove_mirror_chance[2] > 0.0f && tune.grove_thorn_chance[3] > 0.0f);     /* Tidelight: mirrors; Circuit Orchard: thorns */
    CHECK(tune.grove_mirror_chance[4] > 0.0f && tune.grove_thorn_chance[4] > 0.0f);     /* Duskheart: a little of everything */
}

static int count_rows(CellKind kind, int row_from, int row_to)
{
    int n = 0;
    for (int r = row_from; r <= row_to; r++) {
        for (int c = 0; c < GRID_COLS; c++) n += w.grid.cells[r][c] == kind;
    }
    return n;
}

/* A new grove changes the KINDS of the crystals standing, never how many;
 * lumens and blighted crystals stay as they are; inside a grove nothing changes. */
static void test_transmute(void)
{
    const int per = tune.wyrm_every;
    start_game(&w, 206, DIFFICULTY_NORMAL);
    for (int r = 4; r < 18; r++) {            /* a full band, so every grove's share shows */
        for (int c = 0; c < GRID_COLS; c++) grid_set(&w.grid, c, r, c % 6 == 0 ? CELL_LUMEN : CELL_CRYSTAL);
    }
    for (int c = 0; c < GRID_COLS; c += 2) grid_set(&w.grid, c, grid_root_row() + 1, CELL_CRYSTAL);
    w.grid.blight[5][1] = true;               /* a plain blighted one */
    w.grid.hp[6][1] = 1;                      /* a damaged one */
    w.grid.barren[2][2] = true;
    const int total = grid_count_crystals(&w.grid, 0, GRID_ROWS - 1), lumens = grid_count_kind(&w.grid, CELL_LUMEN);
    static Grid before;
    for (int wave = 2; wave <= per * GROVE_COUNT + 1; wave++) {
        before = w.grid;
        events_clear(&w.events);                 /* (only an update clears them; a skip doesn't) */
        world_cheat_skip_wave(&w);
        bool new_grove = w.grove != w.grove_from;
        CHECK(new_grove == saw_event(&w, EVT_FIELD_TRANSMUTED, -1));
        CHECK(grid_count_crystals(&w.grid, 0, GRID_ROWS - 1) == total && grid_count_kind(&w.grid, CELL_LUMEN) == lumens);
        CHECK(w.grid.cells[5][1] == CELL_CRYSTAL && w.grid.blight[5][1]);
        if (wave <= per + 1) CHECK(w.grid.hp[6][1] == 1);                    /* damage is kept (until it has been a thorn: a new thorn is whole) */
        CHECK(w.grid.hp[6][1] <= grid_full_hp((CellKind)w.grid.cells[6][1]));
        if (!new_grove) {
            CHECK(SDL_memcmp(w.grid.cells, before.cells, sizeof before.cells) == 0);
            continue;
        }
        CHECK(!w.grid.barren[2][2]);
        int g = w.grove, root = grid_root_row();
        /* A kind the grove has none of is gone; one it has is there, and never in the root zone. */
        CHECK((grid_count_kind(&w.grid, CELL_MIRROR) > 0) == (tune.grove_mirror_chance[g] > 0.0f));
        CHECK((grid_count_kind(&w.grid, CELL_THORN) > 0) == (tune.grove_thorn_chance[g] > 0.0f));
        CHECK(count_rows(CELL_MIRROR, root, GRID_ROWS - 1) == 0 && count_rows(CELL_THORN, root, GRID_ROWS - 1) == 0);
        float blooms = (float)grid_count_kind(&w.grid, CELL_BLOOM) / (float)(total - lumens);
        CHECK(SDL_fabsf(blooms - tune.grove_bloom_chance[g]) < 0.06f);       /* the grove's share, not piling up grove after grove */
    }
    CHECK(w.grove == 0);                       /* round again: Glasswood has no mirrors or thorns */
}

/* Crystals that grow inside a grove (shot segments, sprouts, seeds) roll its mix. */
static void test_grown_crystals_roll_the_mix(void)
{
    playing_on(207, tune.wyrm_every * 2 + 1);                /* Tidelight Reef */
    CHECK(w.grove == 2);
    for (int r = 4; r < grid_root_row(); r++) {
        for (int c = 0; c < GRID_COLS; c++) world_grow_crystal_at(&w, c, r);
    }
    int grown = grid_count_crystals(&w.grid, 0, GRID_ROWS - 1);
    float mirrors = (float)grid_count_kind(&w.grid, CELL_MIRROR) / (float)grown;
    CHECK(grown > 500 && SDL_fabsf(mirrors - tune.grove_mirror_chance[2]) < 0.05f);
    CHECK(grid_count_kind(&w.grid, CELL_LUMEN) == 0 && grid_count_kind(&w.grid, CELL_THORN) == 0);
    playing_on(208, 1);                                       /* Glasswood: plain and blooms only */
    for (int r = 4; r < grid_root_row(); r++) {
        for (int c = 0; c < GRID_COLS; c++) world_grow_crystal_at(&w, c, r);
    }
    CHECK(grid_count_kind(&w.grid, CELL_MIRROR) + grid_count_kind(&w.grid, CELL_THORN) + grid_count_kind(&w.grid, CELL_LUMEN) == 0);
}

/* --- Coil types --------------------------------------------------------------- */

/* Which types a grove brings follows its tuning row; Glasswood's Coils are plain. */
static void test_types_by_grove(void)
{
    enum { ROLLS = 20000 };
    start_game(&w, 209, DIFFICULTY_NORMAL);
    for (int grove = 0; grove < GROVE_COUNT; grove++) {
        int count[COIL_TYPE_COUNT] = { 0 };
        w.grove = grove;
        for (int i = 0; i < ROLLS; i++) count[coils_roll_type(&w)]++;
        const float n = (float)ROLLS, slack = 0.015f;
        CHECK(SDL_fabsf((float)count[COIL_ARMOURED] / n - tune.coil_armoured_chance[grove]) < slack);
        CHECK(SDL_fabsf((float)count[COIL_PHASE] / n - tune.coil_phase_chance[grove]) < slack);
        CHECK(SDL_fabsf((float)count[COIL_ROOT] / n - tune.coil_root_chance[grove]) < slack);
    }
    CHECK(tune.coil_armoured_chance[0] + tune.coil_phase_chance[0] + tune.coil_root_chance[0] == 0.0f);
    CHECK(tune.coil_armoured_chance[1] > 0.0f && tune.coil_phase_chance[1] == 0.0f && tune.coil_root_chance[1] == 0.0f);   /* Ember: Armoured */
    CHECK(tune.coil_phase_chance[2] > 0.0f && tune.coil_root_chance[2] == 0.0f);                                            /* Tidelight: + Phase */
    CHECK(tune.coil_root_chance[3] > 0.0f);                                                                                 /* Circuit Orchard: + Root */
    /* A real wave in Ember Hollow plans its Coils from that row. */
    start_game(&w, 210, DIFFICULTY_NORMAL);
    int armoured = 0, coils = 0;
    for (int i = 0; i < 400; i++) {
        world_start_wave(&w, tune.wyrm_every + 1);
        for (int k = 0; k < w.spawn_count; k++, coils++) armoured += w.spawns[k].type == COIL_ARMOURED;
    }
    CHECK(SDL_fabsf((float)armoured / (float)coils - tune.coil_armoured_chance[1]) < 0.08f);
}

/* The Armoured Coil: the head's plate takes armoured_plate_hits shots, then
 * the head goes with one more. The segment behind a destroyed head is bare;
 * the piece behind a cut in the MIDDLE grows a plate. */
static void test_armoured(void)
{
    playing_on(211, tune.wyrm_every + 1);
    CHECK(coils_spawn(&w, 8, +1, COIL_ARMOURED) && saw_event(&w, EVT_COIL_ENTERED, 8));
    lay_coil(0, 20, 8);
    const int head = w.coils.coils[0].first;
    CHECK(w.coils.segs[head].armour == tune.armoured_plate_hits + 1);
    for (int i = 0; i < tune.armoured_plate_hits; i++) {
        CHECK(fire_at(grid_cell_center(20, 8)));
        CHECK(coil_segments_alive(&w.coils) == 8);                       /* the plate took it */
    }
    CHECK(w.coils.segs[head].armour == 1);
    int score = w.score;
    CHECK(fire_at(grid_cell_center(20, 8)) && coil_segments_alive(&w.coils) == 7 && w.score > score);
    CHECK(coil_is_head(&w.coils, head + 1) && w.coils.segs[head + 1].armour <= 1);   /* bare */
    CHECK(coil_of(&w.coils, head + 1)->type == COIL_ARMOURED);                        /* still an Armoured Coil */
    /* Cut it in the middle (segment head + 4, at column 16): the piece behind grows a plate. */
    CHECK(fire_at(grid_cell_center(16, 8)) && coil_segments_alive(&w.coils) == 6);
    CHECK(coil_is_head(&w.coils, head + 5) && w.coils.segs[head + 5].armour == tune.armoured_split_plate_hits + 1);
    for (int i = 0; i < tune.armoured_split_plate_hits; i++) {
        CHECK(fire_at(grid_cell_center(15, 8)) && coil_segments_alive(&w.coils) == 6);
    }
    CHECK(fire_at(grid_cell_center(15, 8)) && coil_segments_alive(&w.coils) == 5);
    /* A plain Coil's head has no plate: one shot. */
    playing_on(212, 1);
    CHECK(coils_spawn(&w, 3, +1, COIL_PLAIN));
    lay_coil(0, 20, 8);
    CHECK(fire_at(grid_cell_center(20, 8)) && coil_segments_alive(&w.coils) == 2);
}

/* The lance and a bloom's burst ignore the plate. */
static void test_armour_is_pierced(void)
{
    playing_on(213, tune.wyrm_every + 1);
    int col, row;
    grid_cell_at(w.pruner.pos, &col, &row);
    CHECK(coils_spawn(&w, 2, +1, COIL_ARMOURED));
    lay_coil(0, col, 9);
    w.lance_charge = tune.lance_crystals;
    run(1);
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(coil_segments_alive(&w.coils) < 2);                 /* the plated head went with the lance */
    playing_on(214, tune.wyrm_every + 1);
    CHECK(coils_spawn(&w, 2, +1, COIL_ARMOURED));
    lay_coil(0, 20, 9);
    world_bloom_burst(&w, 20, 10);                            /* a bloom right under the head */
    CHECK(coil_segments_alive(&w.coils) < 2);
}

/* The Phase Coil: of every phase_wave_period segments, phase_wave_width are
 * ghosts; a shot passes through a ghost and kills a solid segment; the wave
 * runs along; a ghost still kills the Pruner; both pieces of a cut stay Phase. */
static void test_phase(void)
{
    playing_on(215, tune.wyrm_every * 2 + 1);
    const int length = tune.phase_wave_period * 2;
    CHECK(coils_spawn(&w, length, +1, COIL_PHASE));
    lay_coil(0, 30, 8);
    const int first = w.coils.coils[0].first;
    int ghosts = 0, ghost = -1, solid = -1;
    for (int i = first; i < first + length; i++) {
        bool g = coil_segment_ghost(&w.coils, i);
        ghosts += g;
        if (g && ghost < 0) ghost = i;
        if (!g && i > first && i < first + length - 1 && solid < 0) solid = i;   /* a solid one in the middle */
    }
    CHECK(ghosts == tune.phase_wave_width * 2 && ghost >= 0 && solid >= 0);
    /* A shot at the ghost goes through (nothing above it: it flies on). The
     * wave is held still for the two shots ('tune' is a plain global: a test
     * may change a value, as long as it puts it back). */
    const float wave_speed = tune.phase_wave_speed;
    tune.phase_wave_speed = 0.0f;
    Vec2 at = coil_segment_pos(&w.coils, ghost, 0.0f);
    put_shot(vec2(at.x, at.y + 30.0f), SHOT_UP);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(coil_segments_alive(&w.coils) == length && w.pruner.shots[0].active);
    CHECK(coil_segment_at(&w.coils, at, tune.pruner_hit_radius) == ghost);       /* ...but it is there for the Pruner */
    CHECK(coil_segment_at_solid(&w.coils, at, tune.coil_hit_radius) < 0);
    /* A shot at a solid segment cuts the Coil; both pieces are Phase Coils. */
    w.pruner.shots[0].active = false;
    at = coil_segment_pos(&w.coils, solid, 0.0f);
    put_shot(vec2(at.x, at.y + 30.0f), SHOT_UP);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(coil_segments_alive(&w.coils) == length - 1);
    tune.phase_wave_speed = wave_speed;
    /* The wave moves: later, other segments are the ghosts. */
    bool moved = false;
    for (int t = 0; t < 240 && !moved; t++) {
        run(1);
        moved = !coil_segment_ghost(&w.coils, ghost);
    }
    CHECK(moved);
    int phase_coils = 0;
    for (int k = 0; k < COIL_MAX; k++) phase_coils += w.coils.coils[k].active && w.coils.coils[k].type == COIL_PHASE;
    CHECK(phase_coils == 2);
    /* No other type ever has ghosts. */
    playing_on(216, 1);
    CHECK(coils_spawn(&w, length, +1, COIL_PLAIN));
    for (int t = 0; t < 200; t++) {
        run(1);
        for (int i = 0; i < length; i++) CHECK(!coil_segment_ghost(&w.coils, i));
    }
}

/* The Root Coil walks straight through crystals and only turns at the
 * field's edges (coil.c alone, no World). */
static void test_root_passes_through(void)
{
    static Grid g;
    static CoilField f;
    grid_clear(&g);
    coil_field_clear(&f, 60.0f);              /* one step a tick */
    const int row = 3;
    for (int c = 5; c < GRID_COLS; c += 4) grid_set_crystal(&g, c, row);
    grid_set_crystal(&g, 0, row);             /* even one in the entry cell */
    grid_set_crystal(&g, GRID_COLS - 1, row + 1);   /* and one where it will drop at the far edge */
    g.thread[row][20] = true;                 /* a Weaver's thread too */
    CHECK(coil_spawn_type(&f, 3, row, +1, COIL_ROOT));
    for (int step = 0; step < GRID_COLS; step++) {
        coil_update(&f, &g, GAME_TICK_DT);
        CHECK(f.segs[0].row == row && f.segs[0].col == step);     /* one cell on every step, whatever is there */
    }
    coil_update(&f, &g, GAME_TICK_DT);
    CHECK(f.segs[0].row == row + 1 && f.segs[0].col == GRID_COLS - 1 && f.segs[0].dir_x == -1);   /* the edge: down and back */
    /* A plain Coil on the same field turns long before the edge. */
    coil_field_clear(&f, 60.0f);
    CHECK(coil_spawn_type(&f, 3, row + 4, +1, COIL_PLAIN));
    grid_set_crystal(&g, 6, row + 4);
    for (int step = 0; step < 12; step++) coil_update(&f, &g, GAME_TICK_DT);
    CHECK(f.segs[0].row > row + 4);
}

/* ...and blights the plain and lumen crystals its head passes through (never
 * a bloom, a mirror or a thorn, never past blight_max), which frenzies it. */
static void test_root_blights(void)
{
    playing_on(217, tune.wyrm_every * 3 + 1);
    CHECK(w.grove == 3);
    const int row = 8;
    grid_set(&w.grid, 10, row, CELL_CRYSTAL);
    grid_set(&w.grid, 12, row, CELL_LUMEN);
    grid_set(&w.grid, 14, row, CELL_BLOOM);
    grid_set(&w.grid, 16, row, CELL_MIRROR);
    grid_set(&w.grid, 18, row, CELL_THORN);
    CHECK(coils_spawn(&w, 3, +1, COIL_ROOT));
    lay_coil(0, 8, row);
    Coil *c = &w.coils.coils[0];
    CHECK(c->speed == tune.root_coil_speed);
    w.coils.steps_per_second = 20.0f;
    bool frenzied = false;
    for (int t = 0; t < 120 && w.coils.segs[c->first].col < 22; t++) {
        run(1);
        frenzied = frenzied || saw_event(&w, EVT_COIL_FRENZIED, -1);
    }
    CHECK(w.coils.segs[c->first].col >= 22 && w.coils.segs[c->first].row == row);   /* straight through all five */
    CHECK(w.grid.blight[row][10] && w.grid.blight[row][12]);
    CHECK(!w.grid.blight[row][14] && !w.grid.blight[row][16] && !w.grid.blight[row][18]);
    CHECK(blighted() == 2 && frenzied && c->frenzy > 0.0f);
    CHECK(grid_count_crystals(&w.grid, row, row) == 5);       /* it destroys nothing */
    /* At blight_max it blights no more. */
    playing_on(218, tune.wyrm_every * 3 + 1);
    for (int i = 0; i < tune.blight_max; i++) {
        grid_set(&w.grid, i % GRID_COLS, 12 + i / GRID_COLS, CELL_CRYSTAL);
        w.grid.blight[12 + i / GRID_COLS][i % GRID_COLS] = true;
    }
    grid_set(&w.grid, 10, row, CELL_CRYSTAL);
    CHECK(coils_spawn(&w, 3, +1, COIL_ROOT));
    lay_coil(0, 8, row);
    w.coils.steps_per_second = 20.0f;
    run(40);
    CHECK(!w.grid.blight[row][10] && blighted() == tune.blight_max);
    /* A plain Coil blights nothing. */
    playing_on(219, 1);
    grid_set(&w.grid, 10, row, CELL_CRYSTAL);
    CHECK(coils_spawn(&w, 3, +1, COIL_PLAIN));
    lay_coil(0, 8, row);
    w.coils.steps_per_second = 20.0f;
    run(40);
    CHECK(blighted() == 0);
}

/* After a death the surviving Coils come back from the top AS THEIR TYPES. */
static void test_regroup_keeps_types(void)
{
    playing_on(220, tune.wyrm_every * 2 + 1);
    CHECK(coils_spawn(&w, 6, +1, COIL_ARMOURED) && coils_spawn(&w, 5, -1, COIL_PHASE));
    lay_coil(0, 20, 8);
    lay_coil(1, 20, 12);
    world_kill_pruner(&w);
    run((int)(tune.pruner_dead_time * (float)GAME_TICK_RATE) + 2);
    CHECK(w.pruner.alive && w.spawn_count == 2);
    int of_type[COIL_TYPE_COUNT] = { 0 };
    for (int i = 0; i < w.spawn_count; i++) of_type[w.spawns[i].type] += w.spawns[i].length;
    CHECK(of_type[COIL_ARMOURED] == 6 && of_type[COIL_PHASE] == 5 && of_type[COIL_PLAIN] == 0);
    w.coils.steps_per_second = 10.0f;
    run((int)(tune.coil_spawn_gap * (float)GAME_TICK_RATE) + 60);
    int armoured = 0, phase = 0;
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &w.coils.coils[k];
        if (!c->active) continue;
        armoured += c->type == COIL_ARMOURED;
        phase    += c->type == COIL_PHASE;
        if (c->type == COIL_ARMOURED) CHECK(w.coils.segs[c->first].armour == tune.armoured_plate_hits + 1);   /* a fresh plate */
    }
    CHECK(armoured == 1 && phase == 1);
}

/* The dev cheat (F5) brings each creature and then each Coil type in turn. */
static void test_cheat_brings_types(void)
{
    playing_on(221, 1);
    bool seen[COIL_TYPE_COUNT] = { false };
    for (int i = 0; i < 7; i++) world_cheat_spawn_creature(&w);
    for (int k = 0; k < COIL_MAX; k++) {
        if (w.coils.coils[k].active) seen[w.coils.coils[k].type] = true;
    }
    CHECK(w.cheated && seen[COIL_ARMOURED] && seen[COIL_PHASE] && seen[COIL_ROOT] && !seen[COIL_PLAIN]);
}

/* The demo bot copes with every grove's crystals and Coils: started in each
 * grove (immortal, so it keeps going), it gets through at least a wave in two and a half
 * minutes (it averages about two). A guard with headroom against a rule
 * that leaves the bot stuck, not an exact number. */
static void test_bot_copes(void)
{
    for (int grove = 1; grove < GROVE_COUNT; grove++) {
        const int start = tune.wyrm_every * grove + 1;
        start_game(&w, 300u + (Uint64)grove, DIFFICULTY_NORMAL);
        world_cheat_set_immortal(&w, true);
        while (w.wave < start) world_cheat_skip_wave(&w);
        SDL_memset(&in, 0, sizeof in);
        for (int t = 0; t < 150 * GAME_TICK_RATE; t++) {
            demo_bot_input(&w, &in, (Uint64)t);
            world_update(&w, &in, GAME_TICK_DT);
        }
        CHECK(w.wave >= start + 1);
    }
}

int main(void)
{
    test_mirror_reflects();
    test_reflected_shot_hits();
    test_mirror_breaks();
    test_thorn();
    test_grove_mix();
    test_transmute();
    test_grown_crystals_roll_the_mix();
    test_types_by_grove();
    test_armoured();
    test_armour_is_pierced();
    test_phase();
    test_root_passes_through();
    test_root_blights();
    test_regroup_keeps_types();
    test_cheat_brings_types();
    test_bot_copes();
    return test_finish();
}
