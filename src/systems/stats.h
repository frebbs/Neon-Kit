/* =============================================================================
 * systems/stats.h: lifetime STATISTICS (M10), driven by game events
 *
 * Like the achievements, the stats are an event-bus LISTENER: gameplay
 * never calls them. Each event adds to a counter or raises a best value
 * ("kills", "best combo"). Events from a cheated run are ignored, exactly
 * as the achievements ignore them.
 *
 * Every stat is described by one row of a table in stats.c (its name in
 * the file, its label on screen, whether it adds up or keeps the best), so
 * adding a stat is one enum entry and one table row.
 *
 * Saved in the pref folder as stats.cfg ("key = value", systems/kvfile.c).
 * Plain numbers in a fixed array: nothing to free.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "core/events.h"

typedef enum StatId {
    STAT_GAMES,            /* games started */
    STAT_GAMES_FINISHED,   /* games that reached game over */
    STAT_PLAY_SECONDS,     /* time spent playing (not paused, not in menus) */
    STAT_TOTAL_SCORE,
    STAT_BEST_SCORE,
    STAT_WAVES_CLEARED,
    STAT_BEST_WAVE,        /* the highest wave cleared */
    STAT_SHOTS,            /* shots fired */
    STAT_MISSES,           /* shots that flew off the top */
    STAT_DEATHS,
    STAT_BEST_COMBO,
    STAT_EXTRA_LIVES,
    STAT_SEGMENTS,         /* Coil segments shot (heads included) */
    STAT_HEADS,            /* Coil heads shot */
    STAT_SPLITS,           /* Coils cut in two */
    STAT_CRYSTALS,         /* crystals destroyed */
    STAT_BLOOMS,           /* bloom crystals burst */
    STAT_HARVESTED,        /* lumen crystals harvested */
    STAT_BEST_HARVEST,     /* the most harvested after one wave */
    /* M11: the events the big pass added. */
    STAT_GUARDIANS,        /* guardians beaten (any of the five) */
    STAT_CAPSULES,         /* capsules taken */
    STAT_SPECIALS,         /* specials fired */
    STAT_ELITES,           /* Elites destroyed */
    STAT_UPGRADES,         /* upgrades chosen */
    STAT_CREATURES,        /* moths, Sowers, Wisps and Weavers shot */
    STAT_BLIGHT,           /* crystals cleansed of blight */
    STAT_THREADS,          /* Weaver threads cut */
    STAT_REFLECTIONS,      /* shots turned by a mirror crystal */
    STAT_VINES,            /* Tanglewood vines cut at the root */
    STAT_HEARTS_HEALED,    /* rings healed round the Blight Heart */
    STAT_MINES,            /* Coil heads that tripped a Seed Mine */
    STAT_QUIET,            /* times Classic's list was finished ("THE THICKET IS QUIET") */
    STAT_SURGES,           /* surges taken */
    STAT_SHIELDS,          /* hits a shield absorbed */
    STAT_COUNT
} StatId;

typedef struct Stats {
    long long value[STAT_COUNT];   /* 64-bit: total score and play time grow for years */
    float     play_fraction;       /* play time below one whole second, carried over */
    bool      dirty;               /* changed since the last write */
} Stats;

void stats_init(Stats *s);   /* all zero */

/* The event-bus listener ('ctx' must be a Stats *) and its typed version. */
void stats_listener(void *ctx, const GameEvent *e);
void stats_on_event(Stats *s, const GameEvent *e);

/* Adds play time (the App calls it every tick of PLAYING). */
void stats_add_play_time(Stats *s, float seconds);

/* For the stats screen: the label ("WAVES CLEARED") and the value as
 * text ("12", "1:05:30" for time, "87%" for accuracy). */
const char *stats_label(StatId id);
void        stats_value_text(const Stats *s, StatId id, char *out, size_t size);

/* Shot accuracy in percent (0 if no shots yet). */
int stats_accuracy(const Stats *s);

/* Text <-> file. format returns the length, 0 if 'size' is too small. */
void   stats_parse(Stats *s, const char *text);
size_t stats_format(const Stats *s, char *buffer, size_t size);
bool   stats_read_file(Stats *s, const char *path);    /* false if missing (first run) */
bool   stats_write_file(Stats *s, const char *path);   /* clears 'dirty' */
