/* =============================================================================
 * systems/walker3d.h: a basic ground unit that walks the nav map to a target
 *
 * A WALKER is a body moved exactly as a player is (physics/pmove3d.h: the
 * same box, steps, slopes and falls, through the game's trace callback),
 * driven by a small MIND, a state machine:
 *   IDLE    stands a while, then WANDERs;
 *   WANDER  walks to a spot near its home (on the walking map when there is
 *           one), then idles again;
 *   CHASE   on seeing the target within its sight range: follows the nav's
 *           flow field to it (systems/nav3d.h: round walls, up stairs,
 *           never through a barrier), walking straight where the map says
 *           a straight walk is safe; loses interest after a while unseen;
 *   ATTACK  in reach and seeing it: a wind-up, one blow (an event with its
 *           damage: the game applies it), a pause;
 *   HURT    a stagger when hit (by its pain chance), then CHASE;
 *   DEAD    lies where it fell (the body still falls and slides to rest).
 * Every number is in a Walker3Config (walker3_config_default), one per KIND
 * (WALKERS3_KINDS of them, a game's own: a fast one, a tough one...); a
 * game with kinds of its own moves adds them on top, reading the states.
 *
 * EVENTS OUT (spotted, swing, hit, hurt, died), this tick's only.
 * DETERMINISTIC: each walker has its own random stream (core/rng.h) seeded
 * at its spawn, so the same spawns, world and ticks give the same game.
 * Fixed pool with active flags; no drawing (render3d/props3d.h's rigs draw
 * one from its state, state_time and walk cycle), no clock. The mind is
 * Neon FPV's zombie (game/monster.c), with the idle and wander added.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/rng.h"
#include "physics/pmove3d.h"
#include "render3d/math3d.h"
#include "systems/nav3d.h"

enum {
    WALKERS3_MAX = 32,
    WALKERS3_KINDS = 8,
    WALKERS3_EVENTS = 64,
};

typedef enum Walker3State {
    WALKER3_IDLE,
    WALKER3_WANDER,
    WALKER3_CHASE,
    WALKER3_ATTACK,
    WALKER3_HURT,
    WALKER3_DEAD,
} Walker3State;

/* One kind's numbers (metres, seconds, radians). */
typedef struct Walker3Config {
    int   health;
    float speed;             /* chasing, metres a second */
    float wander_speed;      /* wandering */
    float turn_rate;         /* radians a second */
    float sight_range;       /* it notices a target it sees this near */
    float lose_time;         /* seconds unseen before a chase is given up */
    float reach;             /* a blow reaches this far (flat) ... */
    float reach_height;      /* ... and this far up or down */
    int   damage;
    float windup, recover;   /* seconds to the blow, and after it */
    float cooldown;          /* seconds from one attack's start to the next */
    float hurt_time;         /* a stagger's length */
    float pain_chance;       /* 0..1: how often a hit staggers it */
    float idle_time;         /* seconds it idles (0.5 .. 1.5 times this) */
    float wander_time;       /* the most seconds a wander takes */
    float wander_radius;     /* metres round its home it wanders */
    float repath;            /* seconds between asking the map for the way again */
    float eye_height;        /* its eyes above its feet */
    float stride;            /* walk-cycle radians a metre walked (the drawing's legs) */
    float knockback;         /* metres a second of push a point of damage gives */
} Walker3Config;

Walker3Config walker3_config_default(void);

typedef struct Walker3 {
    bool         active;
    int          kind;          /* 0 .. WALKERS3_KINDS - 1: which config */
    Walker3State state;
    float        state_time;    /* seconds in this state */
    PmoveBody    body;          /* where it is and how it moves; body.yaw is where it faces */
    int          health;
    float        attack_clock;  /* seconds until it may start another attack */
    bool         struck;        /* this attack's blow was dealt */
    bool         sees;          /* it saw the target this tick */
    float        unseen;        /* seconds since it last saw the target */
    int          node, goal;    /* its nav node, and the node it finds its way to (-1 none) */
    float        path_clock;
    Vec3         aim;           /* where it walks now (feet) */
    Vec3         home;          /* the middle of its wander */
    Vec3         wander_to;
    float        walk, prev_walk;   /* the walk cycle, radians */
    float        hurt_flash;    /* 0..1 after a hit, fading */
    Rng          rng;           /* its own randomness */
} Walker3;

typedef enum Walker3EventKind {
    WALKER3_EV_SPOTTED,      /* it saw the target and gives chase */
    WALKER3_EV_SWING,        /* an attack started */
    WALKER3_EV_HIT,          /* the blow landed: 'damage' to the target */
    WALKER3_EV_HURT,         /* it was hit (and lives) */
    WALKER3_EV_DIED,
} Walker3EventKind;

typedef struct Walker3Event {
    Walker3EventKind kind;
    int  walker;
    int  type;               /* its kind */
    int  damage;
    Vec3 pos;                /* its feet */
} Walker3Event;

/* The game's world: the trace the bodies move by, their numbers, the map,
 * and the line of sight. */
typedef struct Walker3World {
    PmoveWorld         move;     /* the trace callback (physics/pmove3d.h) */
    const PmoveTuning *tuning;   /* the bodies' numbers (NULL: pmove3_default_tuning) */
    Nav3d             *nav;      /* the walking map (NULL or unbuilt: they walk straight) */
    void              *user;     /* handed to 'sees' */
    /* True if a walker's eye sees 'target' (a clear line); NULL: always. */
    bool (*sees)(void *user, Vec3 eye, Vec3 target);
} Walker3World;

typedef struct Walkers3 {
    Walker3Config kinds[WALKERS3_KINDS];
    Walker3       items[WALKERS3_MAX];
    Walker3Event  events[WALKERS3_EVENTS];
    int           event_count;
    int           dropped;
} Walkers3;

/* Empties the pool; every kind gets 'cfg' (NULL: the defaults). */
void walkers3_init(Walkers3 *ws, const Walker3Config *cfg);

/* A walker of 'kind' standing at 'feet' facing 'yaw', idle, its home there,
 * its randomness from 'seed'. Its index, -1 if the pool is full. */
int walkers3_spawn(Walkers3 *ws, int kind, Vec3 feet, float yaw, Uint64 seed, const PmoveTuning *t);

/* One tick of every walker: its mind, then its body. 'target' is the
 * target's feet; 'target_alive' false: no one to hunt. */
void walkers3_tick(Walkers3 *ws, const Walker3World *w, Vec3 target, bool target_alive, float dt);

/* A hit: 'amount' damage, a push along 'dir' (flat, length 1). True if it
 * killed it (once). A hit makes it chase. */
bool walkers3_hurt(Walkers3 *ws, int i, int amount, Vec3 dir);

/* Pushes overlapping walkers (and 'other', a body such as the player; may be
 * NULL) apart, sideways, never into a wall. */
void walkers3_separate(Walkers3 *ws, const Walker3World *w, PmoveBody *other);

bool walker3_alive(const Walker3 *m);
int  walkers3_alive_count(const Walkers3 *ws);
/* Its box (standing). */
void walkers3_box(const Walkers3 *ws, const Walker3World *w, int i, Vec3 *lo, Vec3 *hi);
