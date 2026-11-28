/* =============================================================================
 * tests/test_achievements.c: event bus, sound mapping and achievements
 *
 * Everything here runs without a window or sound card: events are plain
 * structs, so a test can make them up by hand and feed them to a listener,
 * or run a real headless World and dispatch what it emits.
 * ============================================================================= */

#include <stdio.h>
#include <string.h>
#include <SDL3/SDL.h>
#include "audio/sound_events.h"
#include "core/config.h"
#include "core/events.h"
#include "game/demo_bot.h"
#include "game/grove.h"
#include "game/ship.h"
#include "game/world.h"
#include "systems/achievements.h"
#include "systems/stats.h"
#include "core/paths.h"
#include "test_common.h"



/* A made-up event with a game snapshot (Normal, wave 1, 3 lives). */
static GameEvent ev(EventType type)
{
    return (GameEvent){ .type = type, .wave = 1, .lives = 3, .score = 0,
                        .difficulty = DIFFICULTY_NORMAL, .x = 960.0f };
}

/* ---------------------------------------------------------------------------
 * Event bus
 * --------------------------------------------------------------------------- */

/* A listener for the test: counts the events it's given. 'ctx' points at
 * the counter array in the test function. */
static void count_listener(void *ctx, const GameEvent *e)
{
    int *counts = ctx;
    counts[e->type]++;
}

static void test_bus(void)
{
    EventQueue q;
    events_clear(&q);
    q.dropped = 0;

    /* The queue fills up and then refuses, counting the drops. */
    GameEvent e = ev(EVT_SHOT_FIRED);
    for (int i = 0; i < EVENT_QUEUE_MAX; i++) {
        CHECK(events_push(&q, &e));
    }
    CHECK(!events_push(&q, &e));
    CHECK(q.dropped == 1);

    /* Two listeners with their own context both see every event. */
    int a[EVT_COUNT] = { 0 }, b[EVT_COUNT] = { 0 };
    EventBus bus;
    event_bus_init(&bus);
    CHECK(event_bus_subscribe(&bus, count_listener, a));
    CHECK(event_bus_subscribe(&bus, count_listener, b));
    CHECK(!event_bus_subscribe(&bus, NULL, a));
    event_bus_dispatch(&bus, &q);
    CHECK(a[EVT_SHOT_FIRED] == EVENT_QUEUE_MAX && b[EVT_SHOT_FIRED] == EVENT_QUEUE_MAX);

    /* Names round-trip, and unknown names are rejected. */
    for (int t = 0; t < EVT_COUNT; t++) {
        CHECK(event_type_name((EventType)t) != NULL);
        CHECK(event_type_from_name(event_type_name((EventType)t)) == (EventType)t);
    }
    CHECK(event_type_from_name("no_such_event") == EVT_COUNT);
}

/* The events that make a sound play the right one, panned by x. */
static void test_sound_mapping(void)
{
    SfxId id;
    float vol, pan;
    GameEvent e = ev(EVT_SHOT_FIRED);
    e.x = 0.0f;
    CHECK(sound_for_event(&e, &id, &vol, &pan) && id == SFX_PRUNER_SHOT && pan == -1.0f);
    e = ev(EVT_SHOT_FIRED);
    CHECK(sound_for_event(&e, &id, &vol, &pan) && pan == 0.0f);
    e = ev(EVT_PLAYER_HIT);
    CHECK(sound_for_event(&e, &id, &vol, &pan) && id == SFX_PLAYER_EXPLODE);
    e = ev(EVT_WAVE_STARTED);
    CHECK(sound_for_event(&e, &id, &vol, &pan) && id == SFX_WAVE_START);
    e = ev(EVT_SCORE_CHANGED);
    CHECK(!sound_for_event(&e, &id, &vol, &pan));   /* silent */
    e = ev(EVT_SEGMENT_SHOT);
    CHECK(sound_for_event(&e, &id, &vol, &pan) && id == SFX_SEGMENT_POP);
    e.value = 1;                                   /* a head has its own sound */
    CHECK(sound_for_event(&e, &id, &vol, &pan) && id == SFX_HEAD_BURST);
    e = ev(EVT_COMBO_CHANGED);
    e.value = 1;
    CHECK(!sound_for_event(&e, &id, &vol, &pan));   /* a broken chain is silent */
    e.value = 3;
    CHECK(sound_for_event(&e, &id, &vol, &pan) && id == SFX_COMBO_UP);
}

/* ---------------------------------------------------------------------------
 * Achievements
 * --------------------------------------------------------------------------- */

static const char *TEST_DEFS =
    "# test definitions\n"
    "[kills3]\nname = THREE\ndesc = FIRE 3\nevent = shot_fired\ncount = 3\n"
    "[clash2]\nname = MISS\nevent = shot_missed\ncount = 2\nscope = game\n"
    "[hard3]\nname = HARD\nevent = wave_cleared\nmin_wave = 3\nmin_difficulty = Hard\n"
    "[flawless]\nname = CLEAN\nevent = wave_cleared\nflawless = 1\n"
    "[last]\nname = LAST\nevent = wave_cleared\nmax_lives = 1\n"
    "[rich]\nname = RICH\nevent = score_changed\nmin_score = 500\n"
    "[broken]\nname = BROKEN\nevent = not_an_event\n"   /* skipped */
    "[nameless]\nevent = game_over\n"                     /* skipped */
    "stray = 1\n";

static void test_parse_defs(void)
{
    Achievements a;
    CHECK(achievements_parse_defs(&a, TEST_DEFS) == 6);
    int k = achievements_find(&a, "kills3");
    CHECK(k == 0);
    CHECK(SDL_strcmp(a.defs[k].name, "THREE") == 0);
    CHECK(a.defs[k].count == 3 && a.defs[k].event == EVT_SHOT_FIRED);
    CHECK(a.defs[achievements_find(&a, "clash2")].scope == ACH_SCOPE_GAME);
    CHECK(a.defs[achievements_find(&a, "hard3")].min_difficulty == DIFFICULTY_HARD);
    CHECK(a.defs[achievements_find(&a, "last")].max_lives == 1);
    CHECK(a.defs[k].max_lives == -1);   /* default: any */
    CHECK(achievements_find(&a, "broken") == -1);
    CHECK(achievements_find(&a, "nameless") == -1);
    CHECK(achievements_unlocked_count(&a) == 0);
}

static void test_unlocking(void)
{
    Achievements a;
    achievements_parse_defs(&a, TEST_DEFS);
    int kills = achievements_find(&a, "kills3");
    int clash = achievements_find(&a, "clash2");

    /* Lifetime count: unlocks on the 3rd kill, exactly once. */
    GameEvent kill = ev(EVT_SHOT_FIRED);
    achievements_on_event(&a, &kill);
    achievements_on_event(&a, &kill);
    CHECK(!a.unlocked[kills] && a.progress[kills] == 2);
    CHECK(achievements_pop_unlocked(&a) == -1);
    achievements_on_event(&a, &kill);
    CHECK(a.unlocked[kills]);
    CHECK(achievements_pop_unlocked(&a) == kills);
    CHECK(achievements_pop_unlocked(&a) == -1);
    achievements_on_event(&a, &kill);
    CHECK(a.progress[kills] == 3);                  /* capped */
    CHECK(achievements_pop_unlocked(&a) == -1);     /* not again */

    /* Per-game count: a new game wipes progress. */
    GameEvent clash_ev = ev(EVT_SHOT_MISSED), start = ev(EVT_GAME_STARTED);
    achievements_on_event(&a, &clash_ev);
    achievements_on_event(&a, &start);
    achievements_on_event(&a, &clash_ev);
    CHECK(!a.unlocked[clash]);
    achievements_on_event(&a, &clash_ev);
    CHECK(a.unlocked[clash]);

    /* Filters: wave + difficulty. */
    int hard = achievements_find(&a, "hard3");
    GameEvent cleared = ev(EVT_WAVE_CLEARED);
    cleared.wave = 3;
    achievements_on_event(&a, &cleared);            /* Normal: no */
    CHECK(!a.unlocked[hard]);
    cleared.difficulty = DIFFICULTY_INSANE;
    cleared.wave = 2;
    achievements_on_event(&a, &cleared);            /* wave 2: no */
    CHECK(!a.unlocked[hard]);
    cleared.wave = 4;
    achievements_on_event(&a, &cleared);            /* Insane wave 4: yes (hard or above) */
    CHECK(a.unlocked[hard]);

    /* Flawless and lives filters. */
    int flawless = achievements_find(&a, "flawless"), last = achievements_find(&a, "last");
    GameEvent c2 = ev(EVT_WAVE_CLEARED);
    achievements_on_event(&a, &c2);
    CHECK(!a.unlocked[flawless] && !a.unlocked[last]);
    c2.flawless = true;
    c2.lives = 1;
    achievements_on_event(&a, &c2);
    CHECK(a.unlocked[flawless] && a.unlocked[last]);

    /* Score threshold uses the snapshot, not the event's value. */
    int rich = achievements_find(&a, "rich");
    GameEvent sc = ev(EVT_SCORE_CHANGED);
    sc.value = 1000;
    sc.score = 400;
    achievements_on_event(&a, &sc);
    CHECK(!a.unlocked[rich]);
    sc.score = 500;
    achievements_on_event(&a, &sc);
    CHECK(a.unlocked[rich]);
}

static void test_progress_round_trip(void)
{
    Achievements a, b;
    achievements_parse_defs(&a, TEST_DEFS);
    GameEvent kill = ev(EVT_SHOT_FIRED), clash_ev = ev(EVT_SHOT_MISSED), sc = ev(EVT_SCORE_CHANGED);
    achievements_on_event(&a, &kill);
    achievements_on_event(&a, &kill);
    achievements_on_event(&a, &clash_ev);     /* per-game progress: not saved */
    sc.score = 9999;
    achievements_on_event(&a, &sc);           /* unlocks "rich" */
    CHECK(a.dirty);

    char text[4096];
    size_t len = achievements_format_progress(&a, text, sizeof text);
    CHECK(len > 0 && len == strlen(text));

    achievements_parse_defs(&b, TEST_DEFS);
    achievements_parse_progress(&b, text);
    CHECK(b.progress[achievements_find(&b, "kills3")] == 2);
    CHECK(b.progress[achievements_find(&b, "clash2")] == 0);
    CHECK(b.unlocked[achievements_find(&b, "rich")]);
    CHECK(achievements_unlocked_count(&b) == 1);

    /* Junk, unknown ids and too-large counts are handled. */
    achievements_parse_progress(&b, "[progress]\nkills3 = 999\nghost = 5\nlast = x\n[unlocked]\nnope = 1\n");
    CHECK(b.progress[achievements_find(&b, "kills3")] == 3);   /* clamped to the target */
    CHECK(achievements_unlocked_count(&b) == 1);

    char tiny[8];
    CHECK(achievements_format_progress(&a, tiny, sizeof tiny) == 0);

    /* Real file write + read, next to the test binary. */
    char path[1024];
    if (!asset_path(path, sizeof path, "test_achievements.cfg")) {   /* no usable path: stop this test cleanly */
        CHECK(false);
        return;
    }
    CHECK(achievements_write_progress(&a, path));
    CHECK(!a.dirty);
    Achievements c;
    achievements_parse_defs(&c, TEST_DEFS);
    CHECK(achievements_read_progress(&c, path));
    CHECK(c.progress[achievements_find(&c, "kills3")] == 2);
    CHECK(c.unlocked[achievements_find(&c, "rich")]);
    SDL_RemovePath(path);
}

/* The shipped data file must load completely: a typo there would silently
 * drop an achievement. */
static void test_real_data_file(void)
{
    char path[1024];
    if (!asset_path(path, sizeof path, "data/achievements.txt")) {   /* no usable path: stop this test cleanly */
        CHECK(false);
        return;
    }
    Achievements a;
    CHECK(achievements_load_defs(&a, path));
    CHECK(a.count == 52);   /* 11 from the core loop (M1-M3), 36 from the big pass (M11) and 5 for the surges */
    for (int i = 0; i < a.count; i++) {
        CHECK(a.defs[i].desc[0] != '\0');
        CHECK(a.defs[i].icon >= 0 && a.defs[i].icon < ACH_ICON_COUNT);
    }
    int first = achievements_find(&a, "into_the_thicket");
    CHECK(first == 0);
    if (first < 0) return;
    CHECK(a.defs[first].icon == ACH_ICON_WAVE);   /* the default rule for game_started */
    GameEvent start = ev(EVT_GAME_STARTED);
    start.cheated = true;
    achievements_listener(&a, &start);            /* the bus's entry point drops cheated events */
    CHECK(!a.unlocked[first]);                    /* a cheated (or demo) game never counts */
    start.cheated = false;
    achievements_listener(&a, &start);
    CHECK(a.unlocked[first]);
    /* The value filter: only a HEAD (value 1) counts for HEAD HUNTER. */
    int hunter = achievements_find(&a, "head_hunter");
    CHECK(hunter >= 0);
    if (hunter >= 0) {
        GameEvent shot = ev(EVT_SEGMENT_SHOT);
        achievements_on_event(&a, &shot);            /* a body segment */
        CHECK(a.progress[hunter] == 0);
        shot.value = 1;
        achievements_on_event(&a, &shot);
        CHECK(a.progress[hunter] == 1);
        CHECK(a.unlocked[achievements_find(&a, "first_cut")]);
    }
    CHECK(a.defs[achievements_find(&a, "untouched")].icon == ACH_ICON_SKILL);
    CHECK(a.defs[achievements_find(&a, "thicket_warden")].icon == ACH_ICON_HARD);
}

/* A headless game with the real definitions, dispatched through a real
 * bus: the starter must unlock, and every unlock is reported once. */
static void test_bot_session(void)
{
    char path[1024];
    if (!asset_path(path, sizeof path, "data/achievements.txt")) {   /* no usable path: stop this test cleanly */
        CHECK(false);
        return;
    }
    static Achievements a;   /* static: keep it off the stack */
    achievements_load_defs(&a, path);
    EventBus bus;
    event_bus_init(&bus);
    event_bus_subscribe(&bus, achievements_listener, &a);

    static World w;          /* the World is big (the event queue): static too */
    Input in;
    memset(&in, 0, sizeof in);
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 2027 };
    world_start(&w, &setup);
    event_bus_dispatch(&bus, &w.events);

    int popped = 0;
    for (int t = 0; t < GAME_TICK_RATE * 90; t++) {
        demo_bot_input(&w, &in, (Uint64)t);   /* the scripted player: it does cut Coils */
        world_update(&w, &in, GAME_TICK_DT);
        event_bus_dispatch(&bus, &w.events);
        while (achievements_pop_unlocked(&a) >= 0) popped++;
    }
    CHECK(a.unlocked[achievements_find(&a, "into_the_thicket")]);
    CHECK(a.unlocked[achievements_find(&a, "first_cut")]);
    CHECK(popped == achievements_unlocked_count(&a));
    CHECK(!a.unlocked[achievements_find(&a, "thicket_warden")]);   /* this was Normal */
}

/* M10 lifetime stats: counting, bests, cheats ignored, time, text, file. */
static void test_stats(void)
{
    Stats s;
    stats_init(&s);
    GameEvent hit = ev(EVT_PLAYER_HIT);
    for (int i = 0; i < 5; i++) stats_on_event(&s, &hit);
    GameEvent combo = ev(EVT_COMBO_CHANGED);
    combo.value = 6; stats_on_event(&s, &combo);
    combo.value = 3; stats_on_event(&s, &combo);   /* lower: the best stays */
    GameEvent cheat = ev(EVT_PLAYER_HIT);
    cheat.cheated = true;
    stats_on_event(&s, &cheat);                    /* a cheated run never counts */
    CHECK(s.value[STAT_DEATHS] == 5 && s.value[STAT_BEST_COMBO] == 6 && s.dirty);

    GameEvent shot = ev(EVT_SHOT_FIRED), miss = ev(EVT_SHOT_MISSED);
    for (int i = 0; i < 8; i++) stats_on_event(&s, &shot);
    for (int i = 0; i < 2; i++) stats_on_event(&s, &miss);
    CHECK(stats_accuracy(&s) == 75);

    for (int t = 0; t < 60 * 125; t++) stats_add_play_time(&s, 1.0f / 60.0f);   /* 125 s in ticks */
    CHECK(s.value[STAT_PLAY_SECONDS] >= 124 && s.value[STAT_PLAY_SECONDS] <= 125);
    s.value[STAT_PLAY_SECONDS] = 3725;
    char text[64];
    stats_value_text(&s, STAT_PLAY_SECONDS, text, sizeof text);
    CHECK(SDL_strcmp(text, "1:02:05") == 0);
    stats_value_text(&s, STAT_MISSES, text, sizeof text);
    CHECK(SDL_strcmp(text, "75%") == 0);
    stats_value_text(&s, STAT_BEST_COMBO, text, sizeof text);
    CHECK(SDL_strcmp(text, "X6") == 0);
    for (int i = 0; i < STAT_COUNT; i++) CHECK(stats_label((StatId)i)[0] != '\0');

    /* Text round trip, and junk tolerated. */
    s.value[STAT_TOTAL_SCORE] = 123456789012LL;   /* bigger than 32 bits */
    char file[2048];
    CHECK(stats_format(&s, file, sizeof file) > 0);
    Stats t;
    stats_init(&t);
    stats_parse(&t, file);
    CHECK(SDL_memcmp(t.value, s.value, sizeof s.value) == 0);
    stats_parse(&t, "deaths = banana\nbest_wave = -4\nnot_a_stat = 3\n");
    CHECK(t.value[STAT_DEATHS] == 5 && t.value[STAT_BEST_WAVE] == 0);

    /* A headless game: the stats agree with the events that were sent. */
    static World w;
    Stats g;
    stats_init(&g);
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 77 };
    world_start(&w, &setup);
    for (int i = 0; i < w.events.count; i++) stats_on_event(&g, &w.events.items[i]);
    CHECK(g.value[STAT_GAMES] == 1);
}

/* M11: the events of the big pass reach the stats, and a cheated run is ignored. */
static void test_new_stats(void)
{
    static const struct { EventType type; int value; StatId stat; long long want; } ROWS[] = {
        { EVT_GUARDIAN_DEFEATED, 2, STAT_GUARDIANS, 1 },  { EVT_CAPSULE_TAKEN, 0, STAT_CAPSULES, 1 },
        { EVT_SPECIAL_USED, 3, STAT_SPECIALS, 1 },        { EVT_ELITE_KILLED, 1, STAT_ELITES, 1 },
        { EVT_UPGRADE_CHOSEN, 4, STAT_UPGRADES, 1 },      { EVT_MOTH_SHOT, 100, STAT_CREATURES, 1 },
        { EVT_SOWER_SHOT, 0, STAT_CREATURES, 2 },         { EVT_WISP_SHOT, 0, STAT_CREATURES, 3 },
        { EVT_WEAVER_SHOT, 0, STAT_CREATURES, 4 },        { EVT_BLIGHT_CLEANSED, 7, STAT_BLIGHT, 7 },
        { EVT_THREAD_CUT, 0, STAT_THREADS, 1 },           { EVT_SHOT_REFLECTED, 1, STAT_REFLECTIONS, 1 },
        { EVT_VINE_CUT, 2, STAT_VINES, 1 },               { EVT_RING_HEALED, 0, STAT_HEARTS_HEALED, 1 },
        { EVT_MINE_TRIPPED, 3, STAT_MINES, 1 },           { EVT_THICKET_QUIET, 1, STAT_QUIET, 1 },
    };
    Stats s;
    stats_init(&s);
    for (size_t i = 0; i < sizeof ROWS / sizeof ROWS[0]; i++) {
        GameEvent e = ev(ROWS[i].type);
        e.value = ROWS[i].value;
        stats_on_event(&s, &e);
        CHECK(s.value[ROWS[i].stat] == ROWS[i].want);
        e.cheated = true;
        stats_on_event(&s, &e);                       /* a cheated run adds nothing */
        CHECK(s.value[ROWS[i].stat] == ROWS[i].want);
    }
    char file[2048];
    CHECK(stats_format(&s, file, sizeof file) > 0);   /* every stat still fits the file buffer */
}

/* M11: the new achievements fire on the right events and values only. */
static void test_new_achievements(void)
{
    char path[1024];
    if (!asset_path(path, sizeof path, "data/achievements.txt")) {
        CHECK(false);
        return;
    }
    static Achievements a;
    CHECK(achievements_load_defs(&a, path));
    /* Each guardian has its own: the Heart's must not open the Wyrm's. */
    GameEvent d = ev(EVT_GUARDIAN_DEFEATED);
    d.value = 4;
    achievements_on_event(&a, &d);
    CHECK(a.unlocked[achievements_find(&a, "heart_healed")]);
    CHECK(!a.unlocked[achievements_find(&a, "wyrm_breaker")]);
    CHECK(!a.unlocked[achievements_find(&a, "hard_bark")]);    /* Normal */
    CHECK(!a.unlocked[achievements_find(&a, "last_stand")]);   /* three lives left */
    d.value = 0; d.lives = 1; d.difficulty = DIFFICULTY_HARD;
    achievements_on_event(&a, &d);
    CHECK(a.unlocked[achievements_find(&a, "wyrm_breaker")]);
    CHECK(a.unlocked[achievements_find(&a, "hard_bark")] && a.unlocked[achievements_find(&a, "last_stand")]);
    /* Classic's finish counts only in Classic; the second time round needs value 2. */
    GameEvent q = ev(EVT_THICKET_QUIET);
    q.value = 1; q.mode = MODE_ENDLESS;
    achievements_on_event(&a, &q);
    CHECK(!a.unlocked[achievements_find(&a, "thicket_quiet")]);
    q.mode = MODE_CLASSIC;
    achievements_on_event(&a, &q);
    CHECK(a.unlocked[achievements_find(&a, "thicket_quiet")] && !a.unlocked[achievements_find(&a, "second_loop")]);
    q.value = 2;
    achievements_on_event(&a, &q);
    CHECK(a.unlocked[achievements_find(&a, "second_loop")]);
    /* A special's value says which: STASIS (3) is not a PRUNE WAVE (1). */
    GameEvent u = ev(EVT_SPECIAL_USED);
    u.value = 3;
    achievements_on_event(&a, &u);
    CHECK(a.unlocked[achievements_find(&a, "hold_still")] && !a.unlocked[achievements_find(&a, "clean_slate")]);
    /* The mode filter on waves: Endless wave 10 is not Daily wave 5. */
    GameEvent c = ev(EVT_WAVE_CLEARED);
    c.wave = 10; c.mode = MODE_ENDLESS;
    achievements_on_event(&a, &c);
    CHECK(a.unlocked[achievements_find(&a, "endless_growth")] && !a.unlocked[achievements_find(&a, "daily_chore")]);
    GameEvent wp = ev(EVT_WEAPON_CHANGED);
    wp.value = 2;
    achievements_on_event(&a, &wp);
    CHECK(!a.unlocked[achievements_find(&a, "fully_grown")]);
    wp.value = 3;
    achievements_on_event(&a, &wp);
    CHECK(a.unlocked[achievements_find(&a, "fully_grown")]);
}

/* The vector font only has A-Z 0-9 - + . : ! < > / % and space: anything else (an
 * apostrophe, a comma) is drawn as a gap. Every achievement's words, the
 * groves' names and hints and the craft's texts must stay inside it. */
static bool drawable(const char *s)
{
    for (; s != NULL && *s != '\0'; s++) {
        if (SDL_strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-+.:!<>/% ", *s) == NULL) return false;
    }
    return true;
}

static void test_drawable_text(void)
{
    char path[1024];
    static Achievements a;
    if (!asset_path(path, sizeof path, "data/achievements.txt") || !achievements_load_defs(&a, path)) {
        CHECK(false);
        return;
    }
    for (int i = 0; i < a.count; i++) {
        CHECK(drawable(a.defs[i].name) && drawable(a.defs[i].desc));
        if (!drawable(a.defs[i].name) || !drawable(a.defs[i].desc)) fprintf(stderr, "  in %s\n", a.defs[i].id);
    }
    for (int g = 0; g < GROVE_COUNT; g++) CHECK(drawable(grove_get(g)->name) && drawable(grove_get(g)->hint));
    for (int s = 0; s < SHIP_COUNT; s++) {
        const ShipDef *d = ship_def((ShipType)s);
        CHECK(drawable(d->name) && drawable(d->about) && drawable(d->unlock_text));
    }
}

/* M14 review: an id too long for AchievementDef.id is refused as a whole.
 * It used to be cut short, never match its own section again, and use up
 * one of the ACH_MAX slots for every line. */
static void test_long_id(void)
{
    static Achievements a;
    achievements_init(&a);
    /* More lines under the long id than there are slots: before the fix
     * they filled the table and the valid one after them was lost. */
    static char text[8192];
    SDL_strlcpy(text, "[this_is_a_rather_long_achievement_id_x]\n", sizeof text);
    for (int k = 0; k < ACH_MAX + 4; k++) SDL_strlcat(text, "name = LONG\n", sizeof text);
    SDL_strlcat(text, "[short_one]\nname = SHORT\nevent = shot_fired\ncount = 1\n", sizeof text);
    int n = achievements_parse_defs(&a, text);
    CHECK(n == 1 && a.count == 1 && SDL_strcmp(a.defs[0].id, "short_one") == 0);
}

/* M14: every event type has a name, and the name leads back to it (the
 * names table is kept in step with the enum by hand). */
static void test_event_names(void)
{
    for (int t = 0; t < EVT_COUNT; t++) {
        const char *name = event_type_name((EventType)t);
        CHECK(name != NULL && event_type_from_name(name) == (EventType)t);
    }
}

int main(void)
{
    printf("test_achievements\n");
    test_bus();
    test_sound_mapping();
    test_parse_defs();
    test_unlocking();
    test_progress_round_trip();
    test_real_data_file();
    test_bot_session();
    test_stats();
    test_drawable_text();
    test_new_stats();
    test_new_achievements();
    test_long_id();
    test_event_names();
    return test_finish();
}
