/* =============================================================================
 * game/boss.h: the four grove guardians that are not Coils (DESIGN.md 4,
 * "Bosses"): the data of the Bloom Matriarch, the Abyss Lantern, Tanglewood
 * and the Blight Heart
 *
 * Glasswood's guardian, the Lattice Wyrm, is a long Coil (world_guardian.c)
 * and needs nothing here. The other four are one big thing near the top of
 * the field with a WEAK POINT that is only sometimes open, and each has a
 * way of its own to press the player. The rules are in world_bosses.c (what
 * they share) and one world_boss_<name>.c each; the drawing is in
 * world_draw_bosses.c.
 *
 * MEMORY: one Boss struct embedded in the World. Only one guardian is ever
 * alive, so they SHARE the common fields (where it is, its health, whether
 * its weak point is open) and each uses its own few fields below them. The
 * things a guardian owns (the Matriarch's seeds, Tanglewood's vines) are
 * small fixed pools inside the struct: no pointers, nothing to free, and
 * world_start's memset clears it all.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>   /* Uint8 */
#include "core/math.h"

/* Which guardian a grove has, IN GROVE ORDER (game/grove.h): grove 0's is
 * the Wyrm, grove 1's the Matriarch, and so on. The per-guardian tuning
 * rows (tune.boss_hp...) have a column for each of the last four, so
 * BOSS_COLUMN(kind) turns a kind into its column. */
typedef enum GuardianKind {
    GUARDIAN_WYRM,         /* Glasswood: the Lattice Wyrm (a Coil: world_guardian.c) */
    GUARDIAN_MATRIARCH,    /* Ember Hollow: the Bloom Matriarch */
    GUARDIAN_LANTERN,      /* Tidelight Reef: the Abyss Lantern */
    GUARDIAN_TANGLEWOOD,   /* Circuit Orchard: Tanglewood */
    GUARDIAN_HEART,        /* Duskheart: the Blight Heart */
    GUARDIAN_COUNT
} GuardianKind;

#define BOSS_COLUMN(kind) ((int)(kind) - (int)GUARDIAN_MATRIARCH)

enum {
    BOSS_PHASES   = 3,    /* every guardian has three phases, by its health */
    BOSS_SEED_MAX = 16,   /* the Matriarch's seeds in flight */
    BOSS_VINE_MAX = 6,    /* Tanglewood's vines at once */
};

/* What a guardian's attack was (the value of EVT_GUARDIAN_ATTACK). */
typedef enum BossAttack {
    BOSS_ATTACK_VOLLEY,       /* the Matriarch threw seeds */
    BOSS_ATTACK_PULL_WARN,    /* the Lantern is about to pull rows of the field */
    BOSS_ATTACK_PULL,         /* ...and has */
    BOSS_ATTACK_VINE,         /* Tanglewood started a vine */
    BOSS_ATTACK_VINE_ROOTED,  /* a vine reached the root zone and turned to thorns */
    BOSS_ATTACK_PULSE,        /* the Heart pulsed blight into its ring */
} BossAttack;

/* A seed the Matriarch threw: it flies in a straight line to the cell it
 * will sprout in (a BLOOM crystal), unless it is shot on the way. */
typedef struct BossSeed {
    bool active;
    Vec2 pos, prev_pos;    /* prev_pos: last tick (drawing interpolates) */
    Vec2 target;           /* the centre of the cell (col, row) */
    int  col, row;
} BossSeed;

/* One of Tanglewood's vines: a ROOT node at the top of column 'col', and
 * 'length' cells grown down from it. */
typedef struct BossVine {
    bool  active;
    int   col;
    int   length;          /* cells grown below the root (0 = only the root yet) */
    int   hits;            /* shots the root still takes before it is cut */
    float grow;            /* seconds until it grows one more cell */
} BossVine;

typedef struct Boss {
    /* --- what all four share ------------------------------------------ */
    Uint8 kind;            /* a GuardianKind (GUARDIAN_WYRM: this struct is unused) */
    bool  alive;
    Vec2  pos, prev_pos;   /* the middle of its body */
    Vec2  weak, weak_prev; /* its weak point (the lure, the heart...): where a hit counts */
    int   hp, hp_max;      /* hits it can still take: the health bar */
    int   phase;           /* 0, 1, 2 by the health left (phases only go forwards) */
    float time;            /* seconds of fight (frozen by STASIS) */
    bool  open;            /* the weak point can be hurt right now */
    float state_time;      /* seconds left of being open (or closed), where that is timed */
    float coil_timer;      /* seconds until it calls its next Coil */
    float attack_timer;    /* seconds until its own next attack (seeds, a vine, a pulse) */
    float flash;           /* seconds the "just hurt" flash still shows (drawing only) */

    /* --- the Bloom Matriarch -------------------------------------------- */
    BossSeed seeds[BOSS_SEED_MAX];

    /* --- the Abyss Lantern ---------------------------------------------- */
    float dark;            /* 0..1: how dark the field is now (it eases; drawing only) */
    int   lure_hits;       /* hits the lure took since it last lit up */
    float pull_warn;       /* > 0: seconds until the rows below are pulled (the telegraph) */
    int   pull_row;        /* the first of the rows it will pull */
    int   pull_dir;        /* -1 pulls them left, +1 right */

    /* --- Tanglewood ----------------------------------------------------- */
    BossVine vines[BOSS_VINE_MAX];
    int   vines_cut;       /* how many roots have been cut: each sinks the core a row */

    /* --- the Blight Heart ----------------------------------------------- */
    int   ring;            /* the ring to heal now, counted from the OUTSIDE (0) inwards */
    int   ring_cleansed;   /* blighted crystals cleansed in it so far */
} Boss;
