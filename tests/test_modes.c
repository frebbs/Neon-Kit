/* =============================================================================
 * tests/test_modes.c: the game modes (M10): Classic's wave file and its
 * loops, the Endless / Daily generator, the grove modifiers, the Daily seed,
 * and the score tables kept apart by mode and difficulty
 * (game/waves.c, game/world_waves.c, systems/scores.c)
 * ============================================================================= */

#include "test_common.h"
#include "game/grove.h"
#include "game/layout.h"
#include "game/tuning.h"
#include "game/world_internal.h"
#include "systems/scores.h"

static World w;
static Input in;
static WaveSet set;   /* static: too big for the stack */

/* A small valid wave file: five groves of 'per' lines (the rule the parser
 * enforces follows tune.wyrm_every). 'first' is grove 1's first wave line. */
static void make_file(char *out, size_t size, const char *first)
{
    static const char *const GUARDIANS[GROVE_COUNT] = { "wyrm", "matriarch", "lantern", "tanglewood", "heart" };
    size_t used = 0;
    out[0] = '\0';
    for (int g = 0; g < GROVE_COUNT; g++) {
        used += (size_t)snprintf(out + used, size - used, "grove %s   # a comment\n", grove_get(g)->file);
        for (int i = 0; i < tune.wyrm_every - 1; i++) {
            used += (size_t)snprintf(out + used, size - used, "%s\n", (g == 0 && i == 0) ? first : "wave coils=8L,4R");
        }
        used += (size_t)snprintf(out + used, size - used, "\nguardian %s\n", GUARDIANS[g]);
    }
}

/* A good file: every field lands where it should. */
static void test_parse_good(void)
{
    char text[4096], error[200] = "x";
    make_file(text, sizeof text, "wave coils=12L,6aR@3.5,5p?,4rL  speed=1.25  creatures=moth,weaver:2  palette=3");
    CHECK(waves_parse(&set, text, error, sizeof error) && error[0] == '\0');
    CHECK(set.count == tune.wyrm_every * GROVE_COUNT);
    const WaveDef *d = &set.waves[0];
    CHECK(d->coil_count == 4 && d->guardian == WAVE_AUTO && d->palette == 3 && d->speed == 1.25f);
    CHECK(d->coils[0].length == 12 && d->coils[0].side == 1 && d->coils[0].type == COIL_PLAIN && d->coils[0].delay < 0.0f);
    CHECK(d->coils[1].length == 6 && d->coils[1].side == -1 && d->coils[1].type == COIL_ARMOURED && d->coils[1].delay == 3.5f);
    CHECK(d->coils[2].side == 0 && d->coils[2].type == COIL_PHASE && d->coils[3].type == COIL_ROOT);
    CHECK(d->creatures[CREATURE_MOTH] == 1.0f && d->creatures[CREATURE_WEAVER] == 2.0f);
    CHECK(d->creatures[CREATURE_SOWER] == 0.0f && d->creatures[CREATURE_WISP] == 0.0f);   /* not listed: they don't come */
    const WaveDef *plain = &set.waves[1];
    CHECK(plain->speed == 1.0f && plain->palette == WAVE_AUTO && plain->creatures[CREATURE_MOTH] < 0.0f);   /* nothing said */
    for (int g = 0; g < GROVE_COUNT; g++) {   /* each grove's last line is its guardian, in GuardianKind order */
        const WaveDef *boss = &set.waves[(g + 1) * tune.wyrm_every - 1];
        CHECK(boss->guardian == g && boss->coil_count == 0);
    }
    make_file(text, sizeof text, "wave coils=8L creatures=none");
    CHECK(waves_parse(&set, text, NULL, 0));   /* no error buffer is fine */
    for (int k = 0; k < CREATURE_KIND_COUNT; k++) CHECK(set.waves[0].creatures[k] == 0.0f);
}

/* One bad file: refused, the set left empty, the message names the line
 * and holds 'expect'. */
static void bad(const char *text, int line, const char *expect)
{
    char error[200] = "", where[24];
    snprintf(where, sizeof where, "line %d:", line);
    set.count = 99;
    const bool ok = waves_parse(&set, text, error, sizeof error);
    if (ok || set.count != 0 || strstr(error, where) == NULL || strstr(error, expect) == NULL) {
        fprintf(stderr, "  wanted \"%s ... %s\", got \"%s\"\n", where, expect, error);
        g_failures++;
    }
}

/* The same, with the mistake in grove 1's first wave line (line 2 of the file). */
static void bad_wave(const char *wave_line, const char *expect)
{
    char text[4096];
    make_file(text, sizeof text, wave_line);
    bad(text, 2, expect);
}

/* Each kind of bad line. */
static void test_parse_bad(void)
{
    bad_wave("wave coils=L", "starts with its length");
    bad_wave("wave coils=0L", "outside 1");
    bad_wave("wave coils=99L", "outside 1");
    bad_wave("wave coils=8xL", "unknown type 'x'");
    bad_wave("wave coils=8", "needs a side");
    bad_wave("wave coils=8L@soon", "not a time");
    bad_wave("wave coils=8Lx", "unexpected");
    bad_wave("wave coils=", "lists no Coil");
    bad_wave("wave coils=8L coils=4R", "given twice");
    bad_wave("wave coils=1L,1L,1L,1L,1L,1L,1L,1L,1L,1L,1L,1L,1L", "more than");
    bad_wave("wave", "needs coils=");
    bad_wave("wave coils=8L speed=fast", "speed=fast");
    bad_wave("wave coils=8L speed=9", "speed=9");
    bad_wave("wave coils=8L creatures=dragon", "unknown creature 'dragon'");
    bad_wave("wave coils=8L creatures=moth:lots", "not a rate");
    bad_wave("wave coils=8L creatures=", "lists nothing");
    bad_wave("wave coils=8L palette=999", "palette=999");
    bad_wave("wave coils=8L lives=9", "unknown field 'lives='");
    bad_wave("wave coils=8L fast", "expected key=value");
    bad_wave("waev coils=8L", "starts with grove, wave or guardian");
    bad_wave("guardian wyrm", "waves before its guardian");            /* too early in the grove */
    bad("wave coils=8L\n", 1, "before the first 'grove'");
    bad("grove ember_hollow\n", 1, "must be 'glasswood'");
    bad("grove glasswood\nwave coils=8L\ngrove ember_hollow\n", 3, "no guardian line yet");
    bad("grove glasswood\nwave coils=8L\n", 3, "ends after 1 of the");   /* found at the end: the line after the last */
    char text[4096];
    make_file(text, sizeof text, "wave coils=8L");
    char *g = strstr(text, "guardian wyrm");
    memcpy(g, "guardian worm", 13);
    bad(text, tune.wyrm_every + 2, "unknown guardian 'worm'");
    make_file(text, sizeof text, "wave coils=8L");
    g = strstr(text, "guardian wyrm");
    memcpy(g + 13, " speed=2", 8);   /* over the newline and the next line's start: still one bad line */
    bad(text, tune.wyrm_every + 2, "only takes palette=");
    make_file(text, sizeof text, "wave coils=8L");
    strcat(text, "wave coils=8L\n");
    bad(text, GROVE_COUNT * (tune.wyrm_every + 2) + 1, "after the grove's guardian");
}

/* The list compiled into the build is data/groves/classic.txt as THIS
 * parser reads it: the Python baker and the C parser agree on the real file. */
static void test_baked_matches_file(void)
{
    waves_classic_reset();
    const WaveSet *baked = waves_classic();
    CHECK(baked->count == tune.wyrm_every * GROVE_COUNT);
    char *text = SDL_LoadFile(NEON_TEST_WAVES_FILE, NULL);   /* we own it: SDL_free below */
    CHECK(text != NULL);
    if (text == NULL) return;
    char error[200];
    const bool ok = waves_parse(&set, text, error, sizeof error);
    SDL_free(text);
    if (!ok) fprintf(stderr, "  %s\n", error);
    CHECK(ok && set.count == baked->count);
    for (int i = 0; ok && i < baked->count; i++) {
        const WaveDef *a = &baked->waves[i], *b = &set.waves[i];
        bool same = a->coil_count == b->coil_count && a->speed == b->speed && a->palette == b->palette && a->guardian == b->guardian;
        for (int k = 0; k < CREATURE_KIND_COUNT; k++) same = same && a->creatures[k] == b->creatures[k];
        for (int c = 0; same && c < a->coil_count; c++) {
            same = a->coils[c].length == b->coils[c].length && a->coils[c].side == b->coils[c].side &&
                   a->coils[c].type == b->coils[c].type && a->coils[c].delay == b->coils[c].delay;
        }
        if (!same) fprintf(stderr, "  wave %d differs between the baker and the parser\n", i + 1);
        CHECK(same);
    }
}

/* Classic plays the list: wave 1 is the list's first line in the World, the
 * first grove has only plain Coils, and the list's creatures are obeyed. */
static void test_classic_from_the_list(void)
{
    waves_classic_reset();
    const WaveSet *list = waves_classic();
    start_game(&w, 500, DIFFICULTY_NORMAL);
    CHECK(w.spawn_count == list->waves[0].coil_count && w.spawns[0].length == list->waves[0].coils[0].length);
    CHECK(w.modifier == MOD_NONE && w.loop == 0);
    for (int wave = 1; wave <= list->count; wave++) {
        WaveDef d;
        world_wave_def(&d, MODE_CLASSIC, 500, wave);
        const WaveDef *src = &list->waves[wave - 1];
        CHECK(d.coil_count == src->coil_count && d.guardian == src->guardian);
        CHECK((d.guardian >= 0) == guardian_wave(wave));
        CHECK(world_wave_modifier(MODE_CLASSIC, 500, wave) == MOD_NONE);
        float last = 0.0f;
        for (int c = 0; c < d.coil_count; c++) {   /* nothing left open, the times in order */
            CHECK(d.coils[c].length == src->coils[c].length && d.coils[c].side != 0 && d.coils[c].delay >= last);
            CHECK(d.coils[c].type >= 0 && d.coils[c].type < COIL_TYPE_COUNT);
            if (wave < tune.wyrm_every) CHECK(d.coils[c].type == COIL_PLAIN);
            last = d.coils[c].delay;
        }
    }
    /* A list of our own: its creatures line decides who comes (here: nobody,
     * though moths are long past their first wave; then moths at once). */
    char text[4096];
    make_file(text, sizeof text, "wave coils=8L creatures=none");
    CHECK(waves_parse(&set, text, NULL, 0));
    set.waves[1].creatures[CREATURE_MOTH] = 4.0f;   /* wave 2: moths, four times as often */
    waves_classic_use(&set);
    start_game(&w, 501, DIFFICULTY_NORMAL);
    SDL_memset(&in, 0, sizeof in);
    run_ticks(&w, &in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    CHECK(w.phase == PHASE_PLAYING && w.spawn_count == 1 && w.spawns[0].length == 8 && w.spawns[0].side == 1);
    w.coils.steps_per_second = 0.0f;
    w.moth_timer = 0.01f;
    run_ticks(&w, &in, 30);
    CHECK(moth_count(&w.moths) == 0);
    world_cheat_skip_wave(&w);
    run_ticks(&w, &in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    w.coils.steps_per_second = 0.0f;
    w.moth_timer = 1.0f;                       /* a second away at the usual pace: a quarter at rate 4 */
    run_ticks(&w, &in, GAME_TICK_RATE / 4 + 2);
    CHECK(moth_count(&w.moths) == 1);
    /* No usable list: Classic falls back to generated waves (the wave curve). */
    waves_classic_use(NULL);
    start_game(&w, 502, DIFFICULTY_NORMAL);
    CHECK(w.spawn_count == world_wave_coils(1) && w.spawns[0].length == world_wave_coil_length(1));
    waves_classic_reset();
}

/* After the list's last guardian: the victory card and bonus, then the list
 * again, longer and faster (a loop), with the wave number going on. */
static void test_classic_loops(void)
{
    waves_classic_reset();
    const int cycle = waves_classic()->count;
    CHECK(world_wave_loop(MODE_CLASSIC, cycle) == 0 && world_wave_loop(MODE_CLASSIC, cycle + 1) == 1);
    CHECK(world_wave_loop(MODE_ENDLESS, cycle * 3) == 0);
    WaveDef first, again;
    world_wave_def(&first, MODE_CLASSIC, 7, 1);
    world_wave_def(&again, MODE_CLASSIC, 7, cycle + 1);
    CHECK(again.coil_count == first.coil_count);
    CHECK(again.coils[0].length == SDL_min(first.coils[0].length + tune.classic_loop_length, tune.coil_length_max));
    CHECK(again.speed > first.speed && SDL_fabsf(again.speed - first.speed * (1.0f + tune.classic_loop_speed)) < 0.0001f);

    start_game(&w, 503, DIFFICULTY_NORMAL);
    SDL_memset(&in, 0, sizeof in);
    while (w.wave < cycle) world_cheat_skip_wave(&w);
    CHECK(w.guardian && w.quiet_time == 0.0f);
    run_ticks(&w, &in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    const int before = w.score;
    world_cheat_clear_wave(&w);                 /* the last guardian, beaten */
    bool quiet = false;
    for (int t = 0; t < 10 && !quiet; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        quiet = saw_event(&w, EVT_THICKET_QUIET, 1);
    }
    CHECK(quiet && w.phase == PHASE_HARVEST_RUN && w.quiet_time > 0.0f);
    CHECK(w.quiet_bonus == tune.classic_victory_bonus && w.score >= before + tune.classic_victory_bonus);
    /* An earlier guardian gives no such card. */
    start_game(&w, 504, DIFFICULTY_NORMAL);
    while (w.wave < tune.wyrm_every) world_cheat_skip_wave(&w);
    run_ticks(&w, &in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    world_cheat_clear_wave(&w);
    run_ticks(&w, &in, 10);
    CHECK(w.phase == PHASE_HARVEST_RUN && w.quiet_time == 0.0f);
    /* The wave after the list: loop 2, back in the first grove. */
    start_game(&w, 505, DIFFICULTY_NORMAL);
    while (w.wave < cycle + 1) world_cheat_skip_wave(&w);
    CHECK(w.loop == 1 && w.grove == 0 && !w.guardian && w.spawns[0].length == again.coils[0].length);
}

/* The generator is a pure function of the seed and the wave: the same seed
 * gives the same waves and modifiers (whatever was asked before, whatever
 * happens in play), another seed gives others. */
static void test_generator_deterministic(void)
{
    int differ = 0, modifiers_differ = 0;
    for (int wave = 60; wave >= 1; wave--) {        /* backwards: no wave depends on the ones before */
        WaveDef a, b, c;
        world_wave_def(&a, MODE_ENDLESS, 1234, wave);
        world_wave_def(&b, MODE_ENDLESS, 1234, wave);
        world_wave_def(&c, MODE_ENDLESS, 1235, wave);
        CHECK(memcmp(&a, &b, sizeof a) == 0);
        differ += memcmp(&a, &c, sizeof a) != 0;
        CHECK(world_wave_modifier(MODE_ENDLESS, 1234, wave) == world_wave_modifier(MODE_ENDLESS, 1234, wave));
        modifiers_differ += world_wave_modifier(MODE_ENDLESS, 1234, wave) != world_wave_modifier(MODE_ENDLESS, 1235, wave);
        CHECK((a.guardian >= 0) == guardian_wave(wave));
        if (a.guardian >= 0) CHECK(a.guardian == (int)guardian_kind_for_wave(wave) && a.coil_count == 0);
        else CHECK(a.coil_count >= 1 && a.coil_count <= WAVE_SPAWN_MAX);
    }
    CHECK(differ > 20 && modifiers_differ > 5);
    /* Two games on one seed, played differently, meet the same waves. */
    static World other;
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 4321 };
    world_start(&w, &setup);
    world_start(&other, &setup);
    SDL_memset(&in, 0, sizeof in);
    for (int t = 0; t < 300; t++) {                 /* one of them plays a while (its own randomness moves on) */
        fake_input(&in, true, (t / 30) % 2 == 0 ? 1.0f : -1.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    for (int wave = 2; wave <= 14; wave++) {
        world_cheat_skip_wave(&w);
        world_cheat_skip_wave(&other);
        CHECK(w.wave == wave && memcmp(&w.def, &other.def, sizeof w.def) == 0 && w.modifier == other.modifier);
        CHECK(w.spawn_count == other.spawn_count && (w.guardian || w.spawns[0].length == other.spawns[0].length));
    }
    /* Wave 1 of Endless is plain: no modifier before endless_modifier_first_grove. */
    for (int wave = 1; wave <= (tune.endless_modifier_first_grove - 1) * tune.wyrm_every; wave++) {
        CHECK(world_wave_modifier(MODE_ENDLESS, 4321, wave) == MOD_NONE);
    }
}

/* One modifier per grove: the same all through a grove, never the same two
 * groves running, and (over many groves) every one of the five turns up. */
static void test_modifier_per_grove(void)
{
    if (tune.endless_modifier_chance < 1.0f) return;   /* (tuned to "sometimes none": the counts below don't hold) */
    int seen[MOD_COUNT] = { 0 };
    int last = MOD_NONE;
    const int per = tune.wyrm_every, first = (tune.endless_modifier_first_grove - 1) * per + 1;
    for (int grove = 0; grove < 60; grove++) {
        const int wave = first + grove * per;
        const int m = (int)world_wave_modifier(MODE_ENDLESS, 77, wave);
        CHECK(m > MOD_NONE && m < MOD_COUNT && m != last);
        for (int i = 1; i < per; i++) CHECK((int)world_wave_modifier(MODE_ENDLESS, 77, wave + i) == m);
        seen[m]++;
        last = m;
    }
    for (int m = MOD_NONE + 1; m < MOD_COUNT; m++) CHECK(seen[m] > 0);
    /* The first wave of a grove with one announces it. */
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 77 };
    world_start(&w, &setup);
    while (w.wave < first) world_cheat_skip_wave(&w);
    CHECK(w.modifier == (int)world_wave_modifier(MODE_ENDLESS, 77, first) && saw_event(&w, EVT_MODIFIER_STARTED, w.modifier));
    SDL_memset(&in, 0, sizeof in);
    run_ticks(&w, &in, 1);                      /* (a tick empties the event queue) */
    world_cheat_skip_wave(&w);
    CHECK(!saw_event(&w, EVT_MODIFIER_STARTED, -1));   /* ...only the first */
}

/* A game with modifier 'm' on (the dev cheat), playing wave 2 with the
 * Coils held still and no creature coming. */
static void playing_with(GroveModifier m, Uint64 seed)
{
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = seed };
    world_start(&w, &setup);
    SDL_memset(&in, 0, sizeof in);
    while (w.modifier != (int)m) world_cheat_next_modifier(&w);
    world_cheat_skip_wave(&w);                  /* (SWARM changes the next wave's plan) */
    for (int t = 0; t < 600 && w.phase != PHASE_PLAYING; t++) {
        fake_input(&in, false, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
    }
    w.moth_timer = w.sower_timer = w.wisp_timer = w.weaver_timer = 1.0e6f;
    run_ticks(&w, &in, 2);                      /* the wave's first Coil is on the field */
}

/* SWARM: twice the Coils at half the length. */
static void test_modifier_swarm(void)
{
    WaveDef plain;
    world_wave_generate(&plain, 610, 7, true);
    playing_with(MOD_SWARM, 610);
    while (w.wave < 7) world_cheat_skip_wave(&w);
    CHECK(w.modifier == MOD_SWARM && w.cheated);
    CHECK(w.def.coil_count == SDL_min(plain.coil_count * tune.mod_swarm_split, WAVE_SPAWN_MAX));
    CHECK(w.spawn_count == w.def.coil_count);
    float last = 0.0f;
    for (int i = 0; i < w.def.coil_count; i++) {
        const WaveCoil *from = &plain.coils[i / tune.mod_swarm_split];
        CHECK(w.def.coils[i].length == SDL_max(from->length / tune.mod_swarm_split, SDL_min(tune.mod_swarm_min_length, from->length)));
        CHECK(w.def.coils[i].type == from->type && w.def.coils[i].delay >= last);
        last = w.def.coils[i].delay;
    }
    if (tune.mod_swarm_split == 2) CHECK(w.def.coils[0].side == -w.def.coils[1].side);   /* a pair comes from both sides */
}

/* FRENZY: every Coil comes in frenzied. BRITTLE: crystals take one hit
 * (thorns keep theirs). */
static void test_modifier_frenzy_brittle(void)
{
    playing_with(MOD_FRENZY, 611);
    int coils = 0;
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &w.coils.coils[k];
        if (!c->active) continue;
        coils++;
        CHECK(c->frenzy > 0.0f && c->frenzy <= tune.mod_frenzy_time);
    }
    CHECK(coils >= 1);
    world_cheat_next_modifier(&w);              /* FRENZY is the last: round to none */
    CHECK(w.modifier == MOD_NONE);
    coil_field_clear(&w.coils, 0.0f);
    CHECK(coils_spawn(&w, 6, 1, COIL_PLAIN) && w.coils.coils[0].frenzy == 0.0f);   /* without it: calm */

    playing_with(MOD_BRITTLE, 612);
    w.coils.steps_per_second = 0.0f;
    grid_clear(&w.grid);
    grid_set(&w.grid, 5, 8, CELL_CRYSTAL);
    grid_set(&w.grid, 6, 8, CELL_MIRROR);
    grid_set(&w.grid, 7, 8, CELL_THORN);
    CHECK(w.grid.hp[8][5] == grid_full_hp(CELL_CRYSTAL));
    run_ticks(&w, &in, 1);
    CHECK(w.grid.hp[8][5] == SDL_min(tune.mod_brittle_hp, grid_full_hp(CELL_CRYSTAL)));
    CHECK(w.grid.hp[8][6] == SDL_min(tune.mod_brittle_hp, grid_full_hp(CELL_MIRROR)));
    CHECK(w.grid.hp[8][7] == grid_full_hp(CELL_THORN));
    if (tune.mod_brittle_hp == 1) CHECK(grid_damage(&w.grid, 5, 8) && !grid_has_crystal(&w.grid, 5, 8));   /* one hit */
    run_ticks(&w, &in, (int)(tune.crystal_regrow_seconds * (float)GAME_TICK_RATE) + 5);
    CHECK(w.grid.hp[8][6] <= tune.mod_brittle_hp);                 /* ...and it never heals past it */
}

/* OVERGROWTH: crystals heal twice as fast. DARK GROVE: the dark comes on
 * (drawing only: nothing else changes), and lifts for the Harvest Run. */
static void test_modifier_overgrowth_dark(void)
{
    if (tune.crystal_hp >= 2 && tune.crystal_regrow_seconds > 0.0f) {
        const int ticks = (int)(tune.crystal_regrow_seconds * (float)GAME_TICK_RATE);
        const int fast  = (int)(tune.crystal_regrow_seconds * (float)GAME_TICK_RATE / tune.mod_overgrowth_regrow);
        for (int pass = 0; pass < 2; pass++) {
            const bool over = pass == 1;
            playing_with(over ? MOD_OVERGROWTH : MOD_NONE, 613);
            w.coils.steps_per_second = 0.0f;
            grid_clear(&w.grid);
            grid_set(&w.grid, 5, 8, CELL_CRYSTAL);
            w.grid.hp[8][5] = 1;
            run_ticks(&w, &in, fast + 2);
            CHECK((w.grid.hp[8][5] == 2) == over);        /* healed already only in the OVERGROWTH grove */
            run_ticks(&w, &in, ticks - fast);
            CHECK(w.grid.hp[8][5] >= 2);                  /* by the usual time, in both */
            CHECK(modifiers_sprouts(&w) == (over ? tune.mod_overgrowth_sprouts : 1));
        }
    }
    playing_with(MOD_DARK, 614);
    w.coils.steps_per_second = 0.0f;
    run_ticks(&w, &in, (int)((float)GAME_TICK_RATE / tune.mod_dark_rate) + 5);
    CHECK(SDL_fabsf(w.dark - tune.mod_dark) < 0.001f);
    while (!guardian_wave(w.wave)) world_cheat_skip_wave(&w);
    for (int t = 0; t < 600 && w.phase != PHASE_PLAYING; t++) run_ticks(&w, &in, 1);
    world_cheat_clear_wave(&w);
    run_ticks(&w, &in, (int)((float)GAME_TICK_RATE / tune.mod_dark_rate) + 20);
    CHECK(w.phase == PHASE_HARVEST_RUN && w.dark < 0.001f);     /* a reward is never played in the dark */
    start_game(&w, 615, DIFFICULTY_NORMAL);                    /* Classic: never dark */
    run_ticks(&w, &in, 120);
    CHECK(w.dark == 0.0f && w.modifier == MOD_NONE);
}

/* The Daily: the seed is the date's, so the same day is the same run for
 * everyone, and "play again" keeps it; another day is another run. */
static void test_daily(void)
{
    const Uint64 today = waves_daily_seed(20261128), tomorrow = waves_daily_seed(20261129);
    CHECK(today == waves_daily_seed(20261128) && today != tomorrow && today != 0);
    CHECK((today ^ tomorrow) >> 32 != 0);   /* neighbouring days differ in the high bits too: unrelated seeds */
    int differ = 0;
    for (int wave = 1; wave <= 40; wave++) {
        WaveDef a, b, c;
        world_wave_def(&a, MODE_DAILY, today, wave);
        world_wave_def(&b, MODE_DAILY, waves_daily_seed(20261128), wave);
        world_wave_def(&c, MODE_DAILY, tomorrow, wave);
        CHECK(memcmp(&a, &b, sizeof a) == 0);
        differ += memcmp(&a, &c, sizeof a) != 0;
    }
    CHECK(differ > 10);
    /* Game over in the Daily, FIRE: the same seed again (the other modes move on). */
    for (int mode = 0; mode < MODE_COUNT; mode++) {
        GameSetup setup = { .mode = (GameMode)mode, .difficulty = DIFFICULTY_NORMAL, .seed = today };
        world_start(&w, &setup);
        SDL_memset(&in, 0, sizeof in);
        w.lives = 1;
        world_kill_pruner(&w);
        for (int t = 0; t < 600 && w.phase != PHASE_GAME_OVER; t++) run_ticks(&w, &in, 1);
        CHECK(w.phase == PHASE_GAME_OVER);
        run_ticks(&w, &in, (int)(tune.game_over_input_delay * (float)GAME_TICK_RATE) + 2);
        fake_input(&in, true, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        CHECK(w.phase != PHASE_GAME_OVER && w.wave == 1 && w.mode == (GameMode)mode);
        CHECK((w.seed == today) == (mode == MODE_DAILY));
    }
}

/* The twelve tables (three modes x four difficulties) are kept apart, in
 * memory and in the file; the craft is stored; and a cheated, slowed or
 * demo game never counts in any mode. */
static void test_tables(void)
{
    static Scores s, back;
    scores_clear(&s);
    for (int m = 0; m < MODE_COUNT; m++) {
        for (int d = 0; d < DIFFICULTY_COUNT; d++) {
            ScoreEntry e = { .score = 1000 * (m + 1) + d, .wave = 10 + m, .ship = (m + d) % SHIP_COUNT, .initials = "ABC" };
            CHECK(scores_insert(&s, (GameMode)m, (Difficulty)d, &e) == 0);
        }
    }
    for (int m = 0; m < MODE_COUNT; m++) {
        for (int d = 0; d < DIFFICULTY_COUNT; d++) {
            const ScoreTable *t = scores_table(&s, (GameMode)m, (Difficulty)d);
            CHECK(t->count == 1 && t->entries[0].score == 1000 * (m + 1) + d && t->entries[0].ship == (m + d) % SHIP_COUNT);
            CHECK(scores_best(&s, (GameMode)m, (Difficulty)d) == 1000 * (m + 1) + d);
        }
    }
    static char text[8192];
    CHECK(scores_format(&s, text, sizeof text) > 0);
    scores_clear(&back);
    scores_parse(&back, text);
    for (int m = 0; m < MODE_COUNT; m++) {
        for (int d = 0; d < DIFFICULTY_COUNT; d++) {
            const ScoreTable *t = scores_table(&back, (GameMode)m, (Difficulty)d);
            CHECK(t->count == 1 && t->entries[0].score == 1000 * (m + 1) + d && t->entries[0].wave == 10 + m);
            CHECK(t->entries[0].ship == (m + d) % SHIP_COUNT);
        }
    }
    /* A new day empties the Daily tables and no others. */
    s.daily_date = 20261128;
    CHECK(scores_set_today(&s, 20261129));
    for (int d = 0; d < DIFFICULTY_COUNT; d++) {
        CHECK(scores_table(&s, MODE_DAILY, (Difficulty)d)->count == 0);
        CHECK(scores_table(&s, MODE_CLASSIC, (Difficulty)d)->count == 1 && scores_table(&s, MODE_ENDLESS, (Difficulty)d)->count == 1);
    }
    for (int mode = 0; mode < MODE_COUNT; mode++) {
        GameSetup setup = { .mode = (GameMode)mode, .difficulty = DIFFICULTY_NORMAL, .seed = 9 };
        world_start(&w, &setup);
        CHECK(world_hiscore_counts(&w));
        world_cheat_next_modifier(&w);
        CHECK(!world_hiscore_counts(&w));           /* a cheat */
        world_start(&w, &setup);
        world_set_speed(&w, 85);
        CHECK(!world_hiscore_counts(&w));           /* slowed */
        setup.demo = true;
        world_start(&w, &setup);
        CHECK(!world_hiscore_counts(&w));           /* the demo */
    }
}

int main(void)
{
    test_parse_good();
    test_parse_bad();
    test_baked_matches_file();
    test_classic_from_the_list();
    test_classic_loops();
    test_generator_deterministic();
    test_modifier_per_grove();
    test_modifier_swarm();
    test_modifier_frenzy_brittle();
    test_modifier_overgrowth_dark();
    test_daily();
    test_tables();
    waves_classic_reset();
    return test_finish();
}
