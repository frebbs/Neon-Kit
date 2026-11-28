/* =============================================================================
 * systems/rack.h: a rack of weapons (or tools, or spells) with ammo and levels
 *
 * Up to RACK_MAX slots, numbered by the game (its own enum of weapons):
 * each has rounds left and a most it holds, a level (1 .. max_level), and
 * may be UNLIMITED (it never runs out: the standard gun). One slot is in
 * hand. Choosing skips slots that cannot be used; spending the last round
 * puts the FALLBACK slot in hand. What a weapon does, its numbers and its
 * names are the game's; this is only the bookkeeping, so any game with
 * collected weapons can use it. Grown in Neon Skimmer.
 *
 * A plain struct, owned by the game (in its World), no allocation.
 * ============================================================================= */
#pragma once

#include <stdbool.h>

enum { RACK_MAX = 8 };

typedef struct Rack {
    int  count;                 /* slots in use: 0 .. count-1 */
    int  ammo[RACK_MAX];        /* rounds left (an unlimited slot's is not used) */
    int  capacity[RACK_MAX];    /* the most rounds a slot holds */
    int  level[RACK_MAX];       /* 1 .. max_level */
    bool unlimited[RACK_MAX];   /* never runs out */
    int  max_level;
    int  selected;              /* the slot in hand */
    int  fallback;              /* the slot taken when the one in hand runs out (unlimited, as a rule) */
} Rack;

/* 'count' slots, all at level 1 with no rounds, room for nothing; 'fallback' in hand. */
void rack_init(Rack *r, int count, int max_level, int fallback);

/* True if slot 's' can be used now (unlimited, or with rounds). */
bool rack_ready(const Rack *r, int s);

/* Takes slot 's' in hand if it is ready; false if not. */
bool rack_select(Rack *r, int s);

/* The next ready slot after the one in hand ('step' +1) or before it (-1). */
void rack_cycle(Rack *r, int step);

/* Adds rounds to slot 's', up to its capacity; how many were taken. */
int rack_add(Rack *r, int s, int rounds);

/* Raises slot 's' one level; false (nothing changed) at the top. */
bool rack_upgrade(Rack *r, int s);

/* Spends a round of the slot in hand (an unlimited one spends nothing).
 * True if that emptied it, and the fallback is now in hand. */
bool rack_spend(Rack *r);
