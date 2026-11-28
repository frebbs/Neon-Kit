/* =============================================================================
 * tools/replay.c: a fingerprint of the game rules, for safe refactoring
 *
 * Plays a few scripted games headless (fixed seeds, difficulties and
 * inputs) and prints one line per game: a hash of every event the World
 * emitted plus its final state. A PURE refactor (moving code, splitting
 * functions) must print exactly the same lines before and after:
 *
 *     cmake --build build --target neon_replay
 *     ./build/neon_replay > before.txt     (on the old code)
 *     ./build/neon_replay > after.txt      (on the new code)
 *     diff before.txt after.txt            (must print nothing)
 *
 * A real rule change is allowed to change it (that's the point: it shows
 * the change did something). From Neon Bulwark M14.
 *
 * ./build/neon_replay --density   prints the FIELD DENSITY instead: the bot
 * plays long Normal games (with infinite lives, so it keeps going) and the
 * crystal count is printed every 15 seconds, above the root zone and in it
 * (during a Harvest Run, the real field that is set aside, marked 'h').
 * It answers "does the thicket fill up over a game?" (REVIEW NT-03).
 * ./build/neon_replay --density 16   starts those games at wave 16 (any
 * wave), to look at a later grove's crystal mix and Coil types the same way.
 *
 * ./build/neon_replay --bosses [seeds]   is the GUARDIAN report: for each
 * of the five guardian waves the bot (Normal, the starting lives) plays
 * from that wave's start over 'seeds' seeds (20 if not given), for at most
 * 300 s a fight. One line per guardian: how often the bot beat it, how long
 * the fights it won took, and the lives it lost (net: a life earned by
 * score in the fight counts back, so it can be below 0). It answers "can each
 * guardian be beaten, and does every fight end?" (the bot never dodges, so
 * a person does better).
 *
 * ./build/neon_replay --waves [mode] [seed] [count]   prints the WAVE PLAN:
 * what each of the first 'count' waves (30 if not given) of a game brings in
 * 'mode' (classic, endless or daily; endless if not given) with 'seed' (1;
 * for daily a date as yyyymmdd): each grove's modifier, each wave's Coils
 * (length, type, side, time), its speed factor and its guardian. It is what
 * world_wave_def says, so it answers "what will today's Daily be?" and
 * "what did my change to data/groves/classic.txt do?" without playing.
 *
 * ./build/neon_replay --campaign [seeds] [seconds]   is the BALANCE report:
 * the bot plays 'seeds' games (30) of 'seconds' (240) in each mode on each
 * difficulty and the average wave it reached is printed, with one more row:
 * Classic on GENERATED waves (the wave curve the hand-made list replaced),
 * to see whether the list is harder or easier than the curve. The bot never
 * dodges and uses the rewards crudely, so a person does better; what the
 * numbers are for is comparing, before and after a change.
 * ============================================================================= */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/demo_bot.h"
#include "game/world.h"

/* FNV-1a, a tiny well-known hash: feed it bytes, it mixes them in. */
static Uint64 hash_bytes(Uint64 h, const void *data, size_t size)
{
    const Uint8 *p = data;
    for (size_t i = 0; i < size; i++) {
        h ^= p[i];
        h *= 0x100000001B3ull;
    }
    return h;
}

static Uint64 hash_int(Uint64 h, int v) { return hash_bytes(h, &v, sizeof v); }

/* Hashes an event field by field (never the whole struct: padding bytes
 * between fields can hold anything, which would make the hash random). */
static Uint64 hash_event(Uint64 h, const GameEvent *e)
{
    h = hash_int(h, (int)e->type);
    h = hash_int(h, e->value);
    h = hash_int(h, (int)(e->x * 16.0f));
    h = hash_int(h, e->wave);
    h = hash_int(h, e->lives);
    return hash_int(h, e->score);
}

/* 'date' (yyyymmdd): a Daily game of that day (the seed is the date's, and
 * the line shows the date); 0: 'seed' as given. */
static void play(Uint64 seed, Difficulty d, GameMode mode, int seconds, int date)
{
    static World w;   /* static: the World is ~30 KB */
    if (date != 0) seed = waves_daily_seed(date);
    GameSetup setup = { .mode = mode, .difficulty = d, .seed = seed };
    world_start(&w, &setup);
    Uint64 h = 0xCBF29CE484222325ull;
    for (int i = 0; i < w.events.count; i++) h = hash_event(h, &w.events.items[i]);
    Input in;
    memset(&in, 0, sizeof in);
    int events = w.events.count;
    for (int t = 0; t < seconds * GAME_TICK_RATE && w.phase != PHASE_GAME_OVER; t++) {
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
        for (int i = 0; i < w.events.count; i++) h = hash_event(h, &w.events.items[i]);
        events += w.events.count;
    }
    h = hash_int(h, (int)w.phase);
    h = hash_int(h, w.wave);
    h = hash_int(h, w.score);
    h = hash_int(h, w.lives);
    h = hash_bytes(h, w.grid.cells, sizeof w.grid.cells);
    printf("%s %-6llu %-7s %-8s wave %3d score %8d lives %2d %s events %6d hash %016llx\n", date != 0 ? "day " : "seed",
           (unsigned long long)(date != 0 ? (Uint64)date : seed), difficulty_profile(d)->name, game_mode_name(mode),
           w.wave, w.score, w.lives, w.phase == PHASE_GAME_OVER ? "OVER" : "    ", events, (unsigned long long)h);
}

/* One long game, printing the crystal count every 'every' seconds. */
static void density(Uint64 seed, int seconds, int every, int start_wave)
{
    static World w;
    GameSetup setup = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = seed, .infinite_lives = true };
    world_start(&w, &setup);
    while (w.wave < start_wave) world_cheat_skip_wave(&w);   /* a later grove: its crystal mix and Coil types */
    Input in;
    memset(&in, 0, sizeof in);
    printf("seed %-6llu  time:  ", (unsigned long long)seed);
    for (int s = 0; s <= seconds; s += every) printf("%5d", s);
    printf("\n");
    char field[512] = "", root[512] = "";
    size_t fl = 0, rl = 0;
    for (int t = 0; t <= seconds * GAME_TICK_RATE; t++) {
        if (t % (every * GAME_TICK_RATE) == 0) {
            int r0 = grid_root_row();
            /* During a Harvest Run the grid holds the run's own lumens (the real
             * field is set aside in run_saved): count the real one, marked 'h'. */
            const Grid *gr = w.phase == PHASE_HARVEST_RUN ? &w.run_saved : &w.grid;
            fl += (size_t)snprintf(field + fl, sizeof field - fl, "%4d%c", grid_count_crystals(gr, 0, r0 - 1),
                                   w.phase == PHASE_HARVEST_RUN ? 'h' : ' ');
            rl += (size_t)snprintf(root + rl, sizeof root - rl, "%5d", grid_count_crystals(gr, r0, GRID_ROWS - 1));
        }
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
    }
    printf("  field (above root zone): %s\n  root zone:               %s\n  (wave %d at the end; 'h' = during a Harvest Run, the real field counted)\n", field, root, w.wave);
}

/* One guardian fight: from the start of 'wave' until the guardian is
 * beaten (the Harvest Run starts), the bot is out of lives, or 'limit'
 * seconds. Returns the seconds it took if won, -1 if not; '*lives_lost'
 * is set either way. */
static float boss_fight(Uint64 seed, int wave, int limit, int *lives_lost)
{
    static World w;
    GameSetup setup = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = seed };
    world_start(&w, &setup);
    while (w.wave < wave) world_cheat_skip_wave(&w);
    Input in;
    memset(&in, 0, sizeof in);
    const int lives = w.lives;
    float won = -1.0f;
    for (int t = 0; t < limit * GAME_TICK_RATE && w.phase != PHASE_GAME_OVER; t++) {
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
        if (w.phase == PHASE_HARVEST_RUN) {
            won = (float)t / (float)GAME_TICK_RATE;
            break;
        }
    }
    *lives_lost = lives - w.lives;
    return won;
}

static void bosses(int seeds)
{
    static World probe;
    GameSetup setup = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = 1 };
    world_start(&probe, &setup);
    for (int wave = 1, found = 0; wave < 200 && found < 5; wave++) {
        while (probe.wave < wave) world_cheat_skip_wave(&probe);
        if (!probe.guardian) continue;
        found++;
        int wins = 0, lost_total = 0, over = 0;
        float time_total = 0.0f;
        for (int s = 0; s < seeds; s++) {
            int lost = 0;
            float took = boss_fight(1000u + (Uint64)s * 7919u, wave, 300, &lost);
            lost_total += lost;
            if (took >= 0.0f) { wins++; time_total += took; }
            else if (lost >= probe.lives) over++;
        }
        printf("wave %2d %-20s beaten %2d / %2d   avg fight %5.1f s   net lives lost %.2f   bot died %d   timed out %d\n", wave,
               world_guardian_name(&probe), wins, seeds, wins > 0 ? (double)(time_total / (float)wins) : 0.0,
               (double)lost_total / (double)seeds, over, seeds - wins - over);
    }
}

/* The wave the bot reaches in one game of 'seconds'. */
static int reach(Uint64 seed, Difficulty d, GameMode mode, int seconds)
{
    static World w;
    GameSetup setup = { .mode = mode, .difficulty = d, .seed = seed };
    world_start(&w, &setup);
    Input in;
    memset(&in, 0, sizeof in);
    for (int t = 0; t < seconds * GAME_TICK_RATE && w.phase != PHASE_GAME_OVER; t++) {
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
    }
    return w.wave;
}

static void campaign(int seeds, int seconds)
{
    printf("average wave the bot reaches in %d s over %d seeds\n%-22s", seconds, seeds, "");
    for (int d = 0; d < DIFFICULTY_COUNT; d++) printf("%8s", difficulty_profile((Difficulty)d)->name);
    printf("\n");
    for (int row = 0; row <= MODE_COUNT; row++) {
        const GameMode mode = row < MODE_COUNT ? (GameMode)row : MODE_CLASSIC;
        if (row == MODE_COUNT) waves_classic_use(NULL);   /* no list: Classic plays the generated curve */
        printf("%-22s", row < MODE_COUNT ? game_mode_name(mode) : "CLASSIC (generated)");
        for (int d = 0; d < DIFFICULTY_COUNT; d++) {
            int total = 0;
            for (int s = 0; s < seeds; s++) total += reach(1000u + (Uint64)s * 7919u, (Difficulty)d, mode, seconds);
            printf("%8.2f", (double)total / (double)SDL_max(seeds, 1));
            fflush(stdout);
        }
        printf("\n");
    }
    waves_classic_reset();
}

/* The wave plan of a game, as text (see the top of the file). */
static void wave_plan(GameMode mode, Uint64 seed, int count)
{
    static const char TYPE_LETTER[COIL_TYPE_COUNT] = { ' ', 'a', 'p', 'r' };
    static const char *const GUARDIANS[GUARDIAN_COUNT] = { "the Lattice Wyrm", "the Bloom Matriarch", "the Abyss Lantern", "Tanglewood", "the Blight Heart" };
    printf("%s, seed %llu (a = Armoured, p = Phase, r = Root; L / R = the side; @ = seconds into the wave)\n",
           game_mode_name(mode), (unsigned long long)seed);
    int last_modifier = -1;
    for (int wave = 1; wave <= count; wave++) {
        WaveDef d;
        world_wave_def(&d, mode, seed, wave);
        const int modifier = (int)world_wave_modifier(mode, seed, wave);
        if (wave == 1 || modifier != last_modifier || (wave - 1) % 5 == 0) {
            if (modifier != MOD_NONE) printf("  -- %s --\n", grove_modifier_name((GroveModifier)modifier));
            else if (wave > 1 && last_modifier != MOD_NONE) printf("  -- no modifier --\n");
        }
        last_modifier = modifier;
        printf("wave %3d  loop %d  speed x%.2f  ", wave, world_wave_loop(mode, wave) + 1, (double)d.speed);
        if (d.guardian >= 0 && d.guardian < GUARDIAN_COUNT) printf("GUARDIAN: %s", GUARDIANS[d.guardian]);
        for (int i = 0; i < d.coil_count; i++) {
            const WaveCoil *c = &d.coils[i];
            printf("%d%c%c@%.1f  ", c->length, TYPE_LETTER[c->type % COIL_TYPE_COUNT], c->side > 0 ? 'L' : 'R', (double)c->delay);
        }
        printf("\n");
    }
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--campaign") == 0) {
        campaign(argc > 2 ? atoi(argv[2]) : 30, argc > 3 ? atoi(argv[3]) : 240);
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--waves") == 0) {
        GameMode mode = MODE_ENDLESS;
        for (int m = 0; m < MODE_COUNT && argc > 2; m++) {
            if (SDL_strcasecmp(argv[2], game_mode_name((GameMode)m)) == 0) mode = (GameMode)m;
        }
        Uint64 seed = argc > 3 ? (Uint64)strtoull(argv[3], NULL, 10) : 1u;
        if (mode == MODE_DAILY) seed = waves_daily_seed((int)seed);   /* a date in, the day's seed out */
        wave_plan(mode, seed, argc > 4 ? atoi(argv[4]) : 30);
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--bosses") == 0) {
        bosses(argc > 2 ? atoi(argv[2]) : 20);
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--density") == 0) {
        static const Uint64 SEEDS[] = { 1, 2027, 31337 };
        int start_wave = argc > 2 ? atoi(argv[2]) : 1;
        for (size_t s = 0; s < sizeof SEEDS / sizeof SEEDS[0]; s++) density(SEEDS[s], 300, 15, start_wave);
        return 0;
    }
    static const Uint64 SEEDS[] = { 1, 2027, 31337 };
    for (size_t s = 0; s < sizeof SEEDS / sizeof SEEDS[0]; s++) {
        for (int d = 0; d < DIFFICULTY_COUNT; d++) {
            play(SEEDS[s], (Difficulty)d, MODE_CLASSIC, 240, 0);
        }
    }
    play(99, DIFFICULTY_NORMAL, MODE_ENDLESS, 300, 0);
    /* M10: the other modes too (added AFTER the 13 lines above, so those
     * still line up with older output). Endless on two more seeds, and two
     * days of the Daily (the seed is the date's: waves_daily_seed). */
    play(2027, DIFFICULTY_NORMAL, MODE_ENDLESS, 300, 0);
    play(31337, DIFFICULTY_HARD, MODE_ENDLESS, 300, 0);
    play(0, DIFFICULTY_NORMAL, MODE_DAILY, 300, 20261128);
    play(0, DIFFICULTY_NORMAL, MODE_DAILY, 300, 20270101);
    return 0;
}
