/* =============================================================================
 * systems/stats.c: lifetime statistics (see stats.h)
 * ============================================================================= */

#include "systems/stats.h"

#include <SDL3/SDL.h>
#include "systems/kvfile.h"

/* How an event changes a stat. */
typedef enum StatKind {
    STAT_ADD,    /* add up */
    STAT_BEST,   /* keep the highest seen */
} StatKind;

typedef struct StatInfo {
    const char *key;     /* name in stats.cfg */
    const char *label;   /* on the stats screen */
    StatKind    kind;
} StatInfo;

static const StatInfo STAT_INFO[STAT_COUNT] = {
    [STAT_GAMES]          = { "games",          "GAMES PLAYED",      STAT_ADD },
    [STAT_GAMES_FINISHED] = { "games_finished", "GAMES FINISHED",    STAT_ADD },
    [STAT_PLAY_SECONDS]   = { "play_seconds",   "TIME PLAYED",       STAT_ADD },
    [STAT_TOTAL_SCORE]    = { "total_score",    "TOTAL SCORE",       STAT_ADD },
    [STAT_BEST_SCORE]     = { "best_score",     "BEST SCORE",        STAT_BEST },
    [STAT_WAVES_CLEARED]  = { "waves_cleared",  "WAVES CLEARED",     STAT_ADD },
    [STAT_BEST_WAVE]      = { "best_wave",      "FURTHEST WAVE",     STAT_BEST },
    [STAT_SHOTS]          = { "shots",          "SHOTS FIRED",       STAT_ADD },
    [STAT_MISSES]         = { "misses",         "SHOT ACCURACY",     STAT_ADD },   /* shown as a % */
    [STAT_DEATHS]         = { "deaths",         "LIVES LOST",        STAT_ADD },
    [STAT_BEST_COMBO]     = { "best_combo",     "BEST COMBO",        STAT_BEST },
    [STAT_EXTRA_LIVES]    = { "extra_lives",    "EXTRA LIVES EARNED", STAT_ADD },
    [STAT_SEGMENTS]       = { "segments",       "SEGMENTS SHOT",     STAT_ADD },
    [STAT_HEADS]          = { "heads",          "HEADS TAKEN",       STAT_ADD },
    [STAT_SPLITS]         = { "splits",         "COILS CUT",         STAT_ADD },
    [STAT_CRYSTALS]       = { "crystals",       "CRYSTALS BROKEN",   STAT_ADD },
    [STAT_BLOOMS]         = { "blooms",         "BLOOMS BURST",      STAT_ADD },
    [STAT_HARVESTED]      = { "harvested",      "LUMEN HARVESTED",   STAT_ADD },
    [STAT_BEST_HARVEST]   = { "best_harvest",   "BEST HARVEST",      STAT_BEST },
    [STAT_GUARDIANS]      = { "guardians",      "GUARDIANS BEATEN",  STAT_ADD },
    [STAT_CAPSULES]       = { "capsules",       "CAPSULES TAKEN",    STAT_ADD },
    [STAT_SPECIALS]       = { "specials",       "SPECIALS FIRED",    STAT_ADD },
    [STAT_ELITES]         = { "elites",         "ELITES DESTROYED",  STAT_ADD },
    [STAT_UPGRADES]       = { "upgrades",       "UPGRADES CHOSEN",   STAT_ADD },
    [STAT_CREATURES]      = { "creatures",      "CREATURES SHOT",    STAT_ADD },
    [STAT_BLIGHT]         = { "blight",         "BLIGHT CLEANSED",   STAT_ADD },
    [STAT_THREADS]        = { "threads",        "THREADS CUT",       STAT_ADD },
    [STAT_REFLECTIONS]    = { "reflections",    "SHOTS REFLECTED",   STAT_ADD },
    [STAT_VINES]          = { "vines",          "VINES CUT",         STAT_ADD },
    [STAT_HEARTS_HEALED]  = { "rings_healed",   "RINGS HEALED",      STAT_ADD },
    [STAT_MINES]          = { "mines",          "MINES TRIPPED",     STAT_ADD },
    [STAT_QUIET]          = { "quiet",          "THICKET QUIETED",   STAT_ADD },
    [STAT_SURGES]         = { "surges",         "SURGES TAKEN",      STAT_ADD },
    [STAT_SHIELDS]        = { "shields",        "HITS SHIELDED",     STAT_ADD },
};

void stats_init(Stats *s)
{
    SDL_memset(s, 0, sizeof *s);
}

/* Applies 'amount' to stat 'id' the way its kind says. */
static void bump(Stats *s, StatId id, long long amount)
{
    long long *v = &s->value[id];
    if (STAT_INFO[id].kind == STAT_ADD) {
        *v += amount;
    } else if (amount > *v) {
        *v = amount;
    } else {
        return;   /* not a new best: nothing changed */
    }
    s->dirty = true;
}

void stats_on_event(Stats *s, const GameEvent *e)
{
    if (e->cheated) {
        return;   /* dev cheats never count (same rule as the achievements) */
    }
    switch (e->type) {
    case EVT_GAME_STARTED:      bump(s, STAT_GAMES, 1); break;
    case EVT_GAME_OVER:         bump(s, STAT_GAMES_FINISHED, 1); break;
    case EVT_SCORE_CHANGED:     bump(s, STAT_TOTAL_SCORE, e->value); bump(s, STAT_BEST_SCORE, e->score); break;
    case EVT_WAVE_CLEARED:      bump(s, STAT_WAVES_CLEARED, 1); bump(s, STAT_BEST_WAVE, e->wave); break;
    case EVT_SHOT_FIRED:        bump(s, STAT_SHOTS, 1); break;
    case EVT_SHOT_MISSED:       bump(s, STAT_MISSES, 1); break;
    case EVT_PLAYER_HIT:        bump(s, STAT_DEATHS, 1); break;
    case EVT_COMBO_CHANGED:     bump(s, STAT_BEST_COMBO, e->value); break;
    case EVT_EXTRA_LIFE:        bump(s, STAT_EXTRA_LIVES, 1); break;
    case EVT_SEGMENT_SHOT:      bump(s, STAT_SEGMENTS, 1); if (e->value == 1) bump(s, STAT_HEADS, 1); break;
    case EVT_COIL_SPLIT:        bump(s, STAT_SPLITS, 1); break;
    case EVT_CRYSTAL_BROKEN:    bump(s, STAT_CRYSTALS, 1); break;
    case EVT_BLOOM_BURST:       bump(s, STAT_BLOOMS, 1); break;
    case EVT_HARVEST:           bump(s, STAT_HARVESTED, e->value); bump(s, STAT_BEST_HARVEST, e->value); break;
    /* M11 */
    case EVT_GUARDIAN_DEFEATED: bump(s, STAT_GUARDIANS, 1); break;
    case EVT_CAPSULE_TAKEN:     bump(s, STAT_CAPSULES, 1); break;
    case EVT_SPECIAL_USED:      bump(s, STAT_SPECIALS, 1); break;
    case EVT_ELITE_KILLED:      bump(s, STAT_ELITES, 1); break;
    case EVT_UPGRADE_CHOSEN:    bump(s, STAT_UPGRADES, 1); break;
    case EVT_MOTH_SHOT: case EVT_SOWER_SHOT: case EVT_WISP_SHOT: case EVT_WEAVER_SHOT:
                                bump(s, STAT_CREATURES, 1); break;
    case EVT_BLIGHT_CLEANSED:   bump(s, STAT_BLIGHT, e->value); break;   /* value = crystals cleansed */
    case EVT_THREAD_CUT:        bump(s, STAT_THREADS, 1); break;
    case EVT_SHOT_REFLECTED:    bump(s, STAT_REFLECTIONS, 1); break;
    case EVT_VINE_CUT:          bump(s, STAT_VINES, 1); break;
    case EVT_RING_HEALED:       bump(s, STAT_HEARTS_HEALED, 1); break;
    case EVT_MINE_TRIPPED:      bump(s, STAT_MINES, 1); break;
    case EVT_THICKET_QUIET:     bump(s, STAT_QUIET, 1); break;
    case EVT_SURGE_STARTED:     bump(s, STAT_SURGES, 1); break;
    case EVT_SHIELD_ABSORBED:   bump(s, STAT_SHIELDS, 1); break;
    default: break;
    }
}

void stats_listener(void *ctx, const GameEvent *e)
{
    stats_on_event(ctx, e);   /* 'void *' converts to 'Stats *' by itself in C */
}

void stats_add_play_time(Stats *s, float seconds)
{
    /* Whole seconds go into the counter; the rest waits in play_fraction,
     * so 60 ticks of 1/60 s add exactly one second. */
    s->play_fraction += seconds;
    if (s->play_fraction >= 1.0f) {
        int whole = (int)s->play_fraction;
        s->play_fraction -= (float)whole;
        bump(s, STAT_PLAY_SECONDS, whole);
    }
}

const char *stats_label(StatId id)
{
    return (id >= 0 && id < STAT_COUNT) ? STAT_INFO[id].label : "";
}

int stats_accuracy(const Stats *s)
{
    long long shots = s->value[STAT_SHOTS];
    if (shots <= 0) return 0;
    long long hits = SDL_max(shots - s->value[STAT_MISSES], 0);
    return (int)(hits * 100 / shots);
}

void stats_value_text(const Stats *s, StatId id, char *out, size_t size)
{
    long long v = (id >= 0 && id < STAT_COUNT) ? s->value[id] : 0;
    switch (id) {
    case STAT_PLAY_SECONDS:
        SDL_snprintf(out, size, "%lld:%02lld:%02lld", v / 3600, (v / 60) % 60, v % 60);
        break;
    case STAT_MISSES:
        SDL_snprintf(out, size, "%d%%", stats_accuracy(s));   /* %% prints one % */
        break;
    case STAT_BEST_COMBO:
        SDL_snprintf(out, size, "X%lld", v);
        break;
    default:
        SDL_snprintf(out, size, "%lld", v);
        break;
    }
}

/* ---------------------------------------------------------------------------
 * File
 * --------------------------------------------------------------------------- */

static void on_entry(void *ctx, const char *section, const char *key, const char *value)
{
    (void)section;
    Stats *s = ctx;
    long n;
    if (!kv_parse_int(value, &n) || n < 0) return;   /* junk or negative: ignored */
    for (int i = 0; i < STAT_COUNT; i++) {
        if (SDL_strcmp(key, STAT_INFO[i].key) == 0) {
            s->value[i] = n;
            return;
        }
    }
}

void stats_parse(Stats *s, const char *text)
{
    kv_parse(text, on_entry, s);
}

size_t stats_format(const Stats *s, char *buffer, size_t size)
{
    size_t used = 0;
    if (!kv_appendf(buffer, size, &used, "# Neon Thicket lifetime statistics.\n")) return 0;
    for (int i = 0; i < STAT_COUNT; i++) {
        if (!kv_appendf(buffer, size, &used, "%s = %lld\n", STAT_INFO[i].key, s->value[i])) return 0;
    }
    return used;
}

bool stats_read_file(Stats *s, const char *path)
{
    return kv_parse_file(path, on_entry, s);
}

bool stats_write_file(Stats *s, const char *path)
{
    char text[2048];   /* 32 lines of about 25 bytes */
    size_t len = stats_format(s, text, sizeof text);
    if (len == 0 || !kv_write_file(path, text, len)) {
        return false;
    }
    s->dirty = false;
    return true;
}
