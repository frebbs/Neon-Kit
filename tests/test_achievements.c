/* =============================================================================
 * tests/test_achievements.c: event bus, sound mapping and achievements
 *
 * Everything here runs without a window or sound card: events are plain
 * structs, so a test can make them up by hand and feed them to a listener,
 * or run a real headless World and dispatch what it emits.
 * ============================================================================= */

#include <limits.h>   /* INT_MAX, LLONG_MAX: the longest numbers */
#include <stdio.h>
#include <string.h>
#include <SDL3/SDL.h>
#include "audio/sound_events.h"
#include "core/config.h"
#include "core/events.h"
#include "game/demo_bot.h"
#include "game/game_info.h"   /* GAME_SOUND_FOR_EVENT: whether the game picks sounds itself */
#include "game/ship.h"
#include "game/world.h"
#include "systems/achievements.h"
#include "systems/scores.h"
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

    events_clear(&q);   /* on purpose, a new tick does not forget the drop (events.h) */
    CHECK(q.count == 0 && q.dropped == 1);
}

/* The events that make a sound play the right one, panned by x. */
static void test_sound_mapping(void)
{
    SfxId id;
    float vol, pan;
    GameEvent e = ev(EVT_SHOT_FIRED);
    e.x = 0.0f;
    CHECK(sound_for_event(&e, &id, &vol, &pan) && pan == -1.0f);
#ifndef GAME_SOUND_FOR_EVENT
    CHECK(id == SFX_SHOT);   /* (a game with that hook may give its shot a sound of its own) */
#endif
    e = ev(EVT_SHOT_FIRED);
    CHECK(sound_for_event(&e, &id, &vol, &pan) && pan == 0.0f);
    e = ev(EVT_PLAYER_HIT);
    CHECK(sound_for_event(&e, &id, &vol, &pan) && id == SFX_PLAYER_EXPLODE);
    e = ev(EVT_WAVE_STARTED);
    CHECK(sound_for_event(&e, &id, &vol, &pan) && id == SFX_WAVE_START);
    e = ev(EVT_SCORE_CHANGED);
    CHECK(!sound_for_event(&e, &id, &vol, &pan));   /* silent */
    e = ev(EVT_COMBO_CHANGED);
    e.value = 1;
    CHECK(!sound_for_event(&e, &id, &vol, &pan));   /* a broken chain is silent */
    e.value = 3;
    CHECK(sound_for_event(&e, &id, &vol, &pan) && id == SFX_COMBO_UP);
    /* A silent event still writes its outputs: silence, whatever reads them. */
    e = ev(EVT_SCORE_CHANGED);
    id = (SfxId)1;
    vol = 0.7f;
    pan = 0.5f;
    CHECK(!sound_for_event(&e, &id, &vol, &pan) && id == (SfxId)0 && vol == 0.0f && pan == 0.0f);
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

/* Asking by name whether one is unlocked (a game whose craft are opened by
 * achievements asks through the engine: GAME_SHIP_ACHIEVEMENT). */
static void test_is_unlocked(void)
{
    static Achievements a;   /* static: keep the ~6 KB off the stack */
    achievements_parse_defs(&a, TEST_DEFS);
    CHECK(!achievements_is_unlocked(&a, "rich") && !achievements_is_unlocked(&a, "no_such_one"));
    CHECK(!achievements_is_unlocked(&a, NULL));   /* "none": a craft that is always open */
    GameEvent e = ev(EVT_SCORE_CHANGED);
    e.score = 600;
    achievements_on_event(&a, &e);
    CHECK(achievements_is_unlocked(&a, "rich") && !achievements_is_unlocked(&a, "kills3"));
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
    CHECK(a.count > 0);   /* whatever the game ships: all of it must load */
    for (int i = 0; i < a.count; i++) {
        CHECK(a.defs[i].desc[0] != '\0');
        CHECK(a.defs[i].icon >= 0 && a.defs[i].icon < ACH_ICON_COUNT);
    }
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
    /* Every stat of the kit's has a label; a game's RECORD (engine 0.17) has "" and is not shown. */
    for (int i = 0; i < STAT_COUNT; i++) CHECK(stats_label((StatId)i) != NULL && (i > STAT_EXTRA_LIVES || stats_shown((StatId)i)));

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

/* The vector font only has A-Z 0-9 - + . : ! < > / % and space: anything else (an
 * apostrophe, a comma) is drawn as a gap. Every achievement's words and
 * the craft's texts must stay inside it. */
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

/* The save files' write buffers are sized for the worst case, not a guess:
 * every high-score table full of the longest numbers (more than the old
 * 8 KB buffer held), and every stat at its largest, write and read back. */
static void test_full_files(void)
{
    char path[1024];
    if (!asset_path(path, sizeof path, "test_full_scores.cfg")) {   /* no usable path: stop this test cleanly */
        CHECK(false);
        return;
    }
    static Scores s, back;   /* static: a few KB each */
    scores_clear(&s);
    for (int m = 0; m < MODE_COUNT; m++) {
        for (int d = 0; d < DIFFICULTY_COUNT; d++) {
            ScoreTable *t = &s.tables[m][d];
            for (int i = 0; i < SCORES_TOP; i++) {
                t->entries[i] = (ScoreEntry){ .score = INT_MAX - i, .wave = INT_MIN, .ship = INT_MIN, .mark = INT_MIN };
                SDL_strlcpy(t->entries[i].initials, "ZZZ", sizeof t->entries[i].initials);
            }
            t->count = SCORES_TOP;
        }
    }
    s.daily_date = INT_MIN;
    CHECK(scores_write_file(&s, path) && !s.dirty);
    CHECK(scores_read_file(&back, path));
    const ScoreTable *last = scores_table(&back, (GameMode)(MODE_COUNT - 1), (Difficulty)(DIFFICULTY_COUNT - 1));
    CHECK(last->count == SCORES_TOP && last->entries[SCORES_TOP - 1].score == 999999999);   /* read back clamped (scores.c) */
    SDL_RemovePath(path);

    Stats st, st_back;
    stats_init(&st);
    for (int i = 0; i < STAT_COUNT; i++) st.value[i] = LLONG_MAX - i;
    CHECK(asset_path(path, sizeof path, "test_full_stats.cfg") && stats_write_file(&st, path));
    stats_init(&st_back);
    CHECK(stats_read_file(&st_back, path) && SDL_memcmp(st.value, st_back.value, sizeof st.value) == 0);
    SDL_RemovePath(path);
}

int main(void)
{
    printf("test_achievements\n");
    test_bus();
    test_sound_mapping();
    test_parse_defs();
    test_unlocking();
    test_is_unlocked();
    test_progress_round_trip();
    test_real_data_file();
    test_stats();
    test_drawable_text();
    test_long_id();
    test_event_names();
    test_full_files();
    return test_finish();
}
