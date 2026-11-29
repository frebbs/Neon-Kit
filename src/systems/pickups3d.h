/* =============================================================================
 * systems/pickups3d.h: things lying about to be picked up (health, ammo, keys)
 *
 * A POOL of pickups (Pickup3: a kind and an amount of the game's, a spot on
 * the floor, an optional respawn time), each touched when a body's box (or
 * ball) reaches it: within cfg.radius of its spot sideways, measured from the
 * nearest side of the box, and overlapping its height. Taken, it waits its
 * respawn time and comes back (0: gone for good).
 *
 * WHO WANTS IT. A body at full health walks over a medkit and leaves it: the
 * game answers through a callback (Pickups3WantFn) whether this body takes
 * this kind now, and applies it there (heals, adds ammo). No callback: every
 * pickup is taken.
 *
 * EVENTS OUT (Pickup3Event: taken, back), this tick's only, for the game's
 * sounds and words. Pure rules: no drawing, no clock (dt counts), fixed
 * arrays, deterministic (pickups are tested in pool order). The drawing's
 * bob and turn are pure functions of the caller's clock (pickups3_bob,
 * pickups3_spin) for render3d/props3d.h's boxes. Neon FPV's pickups
 * (game/pickup.c), generalised.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "render3d/math3d.h"

enum {
    PICKUPS3_MAX = 64,
    PICKUPS3_EVENTS = 32,
};

typedef struct Pickup3 {
    bool  active;            /* placed (and not gone for good) */
    int   kind;              /* the game's (health, shells, a key...) */
    int   amount;            /* the game's: how much it gives */
    Vec3  pos;               /* its spot, on the floor */
    float respawn_time;      /* seconds it takes to come back once taken; 0: never */
    float wait;              /* > 0: taken, seconds until it is back */
    float phase;             /* radians: its own offset in the bob and turn */
} Pickup3;

typedef enum Pickup3EventKind {
    PICKUP3_EV_TAKEN,
    PICKUP3_EV_BACK,         /* it came back (respawned) */
} Pickup3EventKind;

typedef struct Pickup3Event {
    Pickup3EventKind kind;
    int  pickup;             /* its index */
    int  type;               /* its kind */
    int  amount;
    int  body;               /* who took it (the id given to pickups3_collect), -1 for BACK */
    Vec3 pos;
} Pickup3Event;

typedef struct Pickups3Config {
    float radius;            /* metres sideways from a body's box that reach it */
    float height;            /* metres it stands tall on its spot (a body must overlap that) */
    float bob, bob_rate;     /* the drawing's bob: metres up and down, radians a second */
    float lift;              /* metres over its spot at the bottom of the bob */
    float spin_rate;         /* radians a second it turns */
} Pickups3Config;

Pickups3Config pickups3_config_default(void);

typedef struct Pickups3 {
    Pickups3Config cfg;
    Pickup3        items[PICKUPS3_MAX];
    int            count;                    /* items[0 .. count - 1] were added */
    Pickup3Event   events[PICKUPS3_EVENTS];
    int            event_count;
    int            dropped;
} Pickups3;

/* The game's answer: does 'body' take a pickup of 'kind' and 'amount' now?
 * It applies it as it answers yes. 'user' is the game's. */
typedef bool (*Pickups3WantFn)(void *user, int body, int kind, int amount);

/* Empties 'ps' with the numbers 'cfg' (NULL: the defaults). */
void pickups3_init(Pickups3 *ps, const Pickups3Config *cfg);

/* Places a pickup; returns its index, -1 if the pool is full. */
int pickups3_add(Pickups3 *ps, int kind, int amount, Vec3 pos, float respawn_time);

/* The start of a tick: clears the last tick's events and counts down the
 * taken ones (BACK when one returns). Call before collecting. */
void pickups3_tick(Pickups3 *ps, float dt);

/* Body 'body' (the game's id) with its box (centre, half size) takes every
 * present pickup it touches that it wants. Returns how many it took. */
int pickups3_collect(Pickups3 *ps, int body, Vec3 centre, Vec3 half, Pickups3WantFn want, void *user);

/* The same for a ball (centre, radius): a box of that half size. */
int pickups3_collect_ball(Pickups3 *ps, int body, Vec3 centre, float radius, Pickups3WantFn want, void *user);

/* True if pickup 'i' is there to be taken. */
bool pickups3_present(const Pickups3 *ps, int i);

/* True if a box (centre, half) reaches pickup 'i' (present or not). */
bool pickups3_touches(const Pickups3 *ps, int i, Vec3 centre, Vec3 half);

/* The drawing: how high over its spot pickup 'i' floats at 'time' seconds, and its yaw. */
float pickups3_bob(const Pickups3 *ps, int i, float time);
float pickups3_spin(const Pickups3 *ps, int i, float time);
