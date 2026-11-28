/* =============================================================================
 * game/rewards.h: what the player can win during a run (M8, 2026-11-28):
 * capsules, the timed WEAPONS they carry, the SPECIALS kept in three slots,
 * and the UPGRADES chosen after a guardian
 *
 * This file is only the DATA (what there is, and the state a World keeps);
 * the rules that use it are the World's: world_rewards.c (capsules, weapons,
 * Elites), world_specials.c (the five specials) and world_upgrades.c (the
 * choice after a guardian). world_draw_rewards.c draws it all.
 *
 *   CAPSULE   dropped by a shot creature (a chance per kind; always by an
 *             Elite or a guardian). It sinks slowly into the root zone and
 *             lies there for a while; the Pruner takes it by touch.
 *   WEAPON    RAPID, SPREAD or LANCE+: applies on pickup, runs out after
 *             tune.weapon_time, and LEVELS UP (to 3) when the same capsule
 *             is taken again. One weapon at a time.
 *   SPECIAL   a special capsule holds a random one, for the first free of
 *             three slots; USE fires slot 1 and the others move up.
 *   UPGRADE   after every guardian's Harvest Run: choose 1 of 3. It lasts
 *             the run.
 *
 * MEMORY: fixed pools, embedded in the World (no pointers, nothing to free).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/math.h"

typedef enum WeaponType {
    WEAPON_NONE,
    WEAPON_RAPID,    /* more shots in flight, and faster ones */
    WEAPON_SPREAD,   /* every shot is a fan of three (then five) */
    WEAPON_LANCE,    /* LANCE+: the lance charges from fewer crystals and its beam is wider */
    WEAPON_PIERCE,   /* PIERCE: a shot goes THROUGH the first segments it destroys (1, 2, then 3) */
    WEAPON_COUNT
} WeaponType;

enum { WEAPON_LEVEL_MAX = 3 };   /* (structural: the per-level tuning rows have three columns) */

typedef enum SpecialType {
    SPECIAL_NONE,
    SPECIAL_PRUNE,   /* PRUNE WAVE: every crystal in the root zone is cleared */
    SPECIAL_MINE,    /* SEED MINE: left where the Pruner is; a Coil head that touches it loses its first segments */
    SPECIAL_STASIS,  /* STASIS: the Coils hold still for a few seconds */
    SPECIAL_BURST,   /* LUMEN BURST: everything near the Pruner is damaged, in a great flash */
    SPECIAL_DRONE,   /* GUARDIAN: a drone orbits the Pruner and destroys what it touches */
    SPECIAL_ARC,     /* ARC: lightning leaps from the Pruner to the nearest segments and destroys them */
    SPECIAL_SHIELD,  /* SHIELD: the next hit that would destroy the Pruner is absorbed instead */
    SPECIAL_COUNT
} SpecialType;

/* What a capsule holds. The three weapons each have their own capsule (a
 * pill); a special capsule is a round badge showing which special is inside. */
typedef enum CapsuleKind {
    CAPSULE_RAPID, CAPSULE_SPREAD, CAPSULE_LANCE, CAPSULE_PIERCE,   /* the four weapons, in WeaponType order */
    CAPSULE_SPECIAL,                                                /* a special for the rack */
    CAPSULE_SURGE,                                                  /* rare: a SURGE, short and game-changing */
    CAPSULE_KIND_COUNT
} CapsuleKind;

/* SURGES: a rarer kind of capsule whose effect lasts only seconds (tune.surge_time,
 * one column each) but changes how the game plays. One at a time: a new one
 * replaces the old. The clock runs only while a wave is being played. */
typedef enum SurgeType {
    SURGE_NONE,
    SURGE_OVERDRIVE,   /* OVERDRIVE: many more shots, fast, piercing, and everything scores double */
    SURGE_CHAIN,       /* CHAIN: every segment a shot destroys blows up the Coils around it */
    SURGE_BEAM,        /* BEAM: the lance fires by itself, again and again */
    SURGE_GHOST,       /* GHOST: Coils pass through the Pruner: nothing can hurt it */
    SURGE_COUNT
} SurgeType;

enum { ARC_MAX = 12 };   /* the most segments one ARC can strike (structural: the drawing keeps its points) */

/* The creatures that can drop one, in the order of tune.capsule_chance's columns. */
typedef enum CreatureKind { CREATURE_MOTH, CREATURE_SOWER, CREATURE_WISP, CREATURE_WEAVER, CREATURE_KIND_COUNT } CreatureKind;

/* The upgrades, in the order of tune.upgrade_step's and upgrade_max's columns. */
typedef enum UpgradeType {
    UPGRADE_SHOT,        /* +1 shot in flight */
    UPGRADE_SHOT_SPEED,  /* faster shots */
    UPGRADE_SPEED,       /* a faster Pruner */
    UPGRADE_DASH,        /* a shorter dash cooldown */
    UPGRADE_LANCE,       /* the lance charges from fewer crystals */
    UPGRADE_COMBO,       /* a longer combo window */
    UPGRADE_LIFE,        /* an extra life, now */
    UPGRADE_CAPSULES,    /* capsule weapons last longer, capsules lie longer */
    UPGRADE_LUMENS,      /* lumens pay more (the harvest and the Harvest Run) */
    UPGRADE_COUNT
} UpgradeType;

typedef struct UpgradeDef {
    const char *name;    /* "EXTRA SHOT" */
    const char *about;   /* one line under it */
} UpgradeDef;

enum {
    CAPSULE_MAX   = 8,   /* capsules falling or lying at once (more are simply not dropped) */
    SPECIAL_SLOTS = 3,
    MINE_MAX      = 4,   /* Seed Mines lying at once (a fifth replaces the oldest) */
    UPGRADE_OFFER = 3,   /* "choose 1 of 3" */
};

typedef struct Capsule {
    bool  active;
    Uint8 kind;            /* a CapsuleKind */
    Uint8 special;         /* a special capsule: the SpecialType inside; a SURGE capsule: the SurgeType (rolled when it drops, so its badge shows which) */
    Vec2  pos, prev_pos;   /* prev_pos: last tick (drawing interpolates) */
    float ground_time;     /* seconds it has lain in the root zone (0 while still falling) */
} Capsule;

typedef struct SeedMine {
    bool  active;
    Vec2  pos;
    float life;            /* seconds until it withers by itself */
} SeedMine;

/* Everything about rewards that a World keeps. world_start zeroes it (a new
 * run starts with nothing); only 'upgrades' is meant to last the whole run,
 * the rest comes and goes. */
typedef struct Rewards {
    Capsule  capsules[CAPSULE_MAX];
    Uint8    weapon;                  /* a WeaponType (WEAPON_NONE: the plain shot) */
    Uint8    weapon_level;            /* 1..WEAPON_LEVEL_MAX while a weapon is on */
    float    weapon_time;             /* seconds of it left */
    Uint8    slots[SPECIAL_SLOTS];    /* SpecialTypes; slots[0] is the one USE fires; SPECIAL_NONE = empty */
    SeedMine mines[MINE_MAX];
    float    stasis;                  /* seconds the Coils stay frozen */
    float    drone_time;              /* seconds the Guardian drone still flies (0 = none) */
    float    drone_angle;             /* where on its orbit it is (radians) */
    float    drone_cool;              /* seconds until it may hit again */
    Vec2     drone_pos, drone_prev;
    Uint8    surge;                   /* the SurgeType that is on (SURGE_NONE: none) */
    float    surge_time;              /* seconds of it left */
    float    surge_beam_cool;         /* BEAM: seconds until the lance fires again */
    float    shield_time;             /* SHIELD: seconds it still holds (0 = no shield up) */
    float    drought;                 /* seconds of play since a capsule last dropped (it raises the chance of the next drop) */
    Vec2     arc_to[ARC_MAX];         /* where the last ARC struck (drawing only) */
    int      arc_count;
    float    arc_flash;               /* seconds the lightning is still drawn */
    float    burst_flash;             /* seconds the Lumen Burst's flash is still drawn (drawing only) */
    Vec2     burst_at;
    float    prune_flash;             /* the same for the Prune Wave's sweep */
    Uint8    upgrades[UPGRADE_COUNT]; /* levels taken of each upgrade this run */
    Uint8    offer[UPGRADE_OFFER];    /* the upgrades on offer in PHASE_UPGRADE */
    int      offer_count;             /* how many of them (3, or fewer near the end of the list) */
    int      offer_pick;              /* the one the cursor is on */
    int      offer_move;              /* -1 / 0 / +1: the way the stick was pushed last tick (a push moves once) */
    bool     force_elite;             /* the next creature to arrive is an Elite (the dev cheat, the tests) */
    int      cheat_next;              /* the capsule cheat's next gift (in turn) */
} Rewards;

/* Names for the HUD and the choice screen ("RAPID", "PRUNE WAVE"); "" for NONE. */
const char *weapon_name(WeaponType type);
const char *special_name(SpecialType type);
const char *surge_name(SurgeType type);

/* The upgrade's texts (an out-of-range type gives the first one's). The
 * pointer is into a static table: never free it. */
const UpgradeDef *upgrade_def(UpgradeType type);
