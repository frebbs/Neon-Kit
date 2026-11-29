/* =============================================================================
 * systems/doors3d.h: doors that slide open for whoever may pass, keys by colour
 *
 * A level's DOORS are movers (physics/mover3d.h): slabs that slide out of
 * their doorway (up into the wall, sideways, down into the floor) when
 * someone who may pass comes near, stay open while anyone is about, and
 * slide shut a moment after the last one has gone. A door NEVER closes on a
 * body: a closing door that would touch one stops, and opens again.
 *
 * KEYS. A door may need a KEY: a small number 1..DOORS3_KEYS - 1 (a colour
 * of the game's: red, blue...; 0 is a plain door). A body carries the keys
 * it holds as a Keys3 set (one bit a key). A plain door opens for any body
 * that OPENS doors (DOOR3_BODY_OPENS: the player, a walker); a keyed one only
 * for a body holding its key. A body that is TOLD (DOOR3_BODY_TOLD: the
 * player) walking up to a door it cannot open makes a LOCKED_BUMP event,
 * once each visit.
 *
 * BODIES are a list of boxes the game hands each tick (Door3Body): who is
 * near, who may pass, and what a closing door must not touch (a body with
 * no flags only holds a door open: a corpse, a crate on a lift).
 *
 * EVENTS OUT. Each tick's events (Door3Event: opened, closed, locked-bump)
 * are in the Doors3's list until the next tick: the game turns them into
 * its sounds and words. Pure rules: no drawing, no clock (dt counts the
 * time), fixed arrays, deterministic (the same doors, bodies and ticks give
 * the same states). The drawing of a door is render3d/props3d.h's
 * props3_door; the rules of Neon FPV's doors (game/door.c), generalised.
 *
 * TRACES: doors3_trace clips a box's move by every door in the way, door k
 * numbered first_hit + k (physics/mover3d.h), so a game adds it to its
 * level's trace; doors3_barrier answers systems/nav3d.h's barrier question
 * (a keyed door is a wall to the walking map).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "physics/brush3d.h"
#include "physics/mover3d.h"
#include "render3d/math3d.h"

enum {
    DOORS3_MAX = 32,       /* doors a Doors3 holds */
    DOORS3_KEYS = 8,       /* key numbers 0..7: 0 is a plain door, 1..7 the game's colours */
    DOORS3_EVENTS = 32,    /* events kept a tick (more are counted in 'dropped') */
};

/* A set of keys: bit k is key k. */
typedef Uint32 Keys3;

static inline Keys3 keys3_with(Keys3 set, int key)
{
    return (key > 0 && key < DOORS3_KEYS) ? (set | (1u << key)) : set;
}

static inline bool keys3_has(Keys3 set, int key)
{
    return key <= 0 || (key < DOORS3_KEYS && (set & (1u << key)) != 0);
}

typedef enum Door3State {
    DOOR3_SHUT,
    DOOR3_OPENING,
    DOOR3_OPEN,
    DOOR3_CLOSING,
} Door3State;

typedef struct Door3 {
    bool       active;
    Mover3     mover;        /* the slab where it stands shut, its offset now, passable when fully open */
    Vec3       slide;        /* the way it opens and the whole distance */
    int        key;          /* 0 plain, 1..DOORS3_KEYS - 1 the key it needs */
    int        material;     /* the slab's material (the game's number, copied into mover.shape) */
    Door3State state;
    float      open, prev_open;   /* 0 shut .. 1 open, now and a tick ago (drawing blends them) */
    float      hold;         /* seconds it stays open with nobody near */
    bool       refused;      /* a told body was refused on this visit */
} Door3;

/* What a body may do at a door (Door3Body.flags). */
enum {
    DOOR3_BODY_OPENS = 1,    /* it opens doors it may pass */
    DOOR3_BODY_TOLD = 2,     /* it is told when a door is locked to it (LOCKED_BUMP) */
};

typedef struct Door3Body {
    Vec3  lo, hi;            /* its box */
    Keys3 keys;              /* the keys it holds */
    int   flags;             /* DOOR3_BODY_ */
    int   id;                /* the game's number for it (handed back in events) */
} Door3Body;

typedef enum Door3EventKind {
    DOOR3_EV_OPENED,         /* it started to open (it was shut) */
    DOOR3_EV_CLOSED,         /* it is shut again */
    DOOR3_EV_LOCKED_BUMP,    /* a told body came to it without its key */
    DOOR3_EV_BLOCKED,        /* closing, it met a body and opens again */
} Door3EventKind;

typedef struct Door3Event {
    Door3EventKind kind;
    int door;                /* its index */
    int key;                 /* the door's key */
    int body;                /* the body's id (LOCKED_BUMP, BLOCKED; the first that opened it for OPENED), -1 none */
} Door3Event;

/* The numbers (doors3_config_default gives the engine's, Neon FPV's). */
typedef struct Doors3Config {
    float speed;             /* metres a second a slab slides */
    float hold_time;         /* seconds it stays open after the last body leaves */
    float trigger_range;     /* a body's box this near the shut slab opens it, metres */
    float lock_range;        /* a told body this near a door it cannot open is told */
} Doors3Config;

Doors3Config doors3_config_default(void);

typedef struct Doors3 {
    Doors3Config cfg;
    Door3        doors[DOORS3_MAX];
    int          count;                   /* doors[0 .. count - 1] were added */
    Door3Event   events[DOORS3_EVENTS];   /* this tick's */
    int          event_count;
    int          dropped;                 /* doors or events refused (full): should stay 0 */
} Doors3;

/* Empties 'ds' and gives it the numbers 'cfg' (NULL: the defaults). */
void doors3_init(Doors3 *ds, const Doors3Config *cfg);

/* Adds a door filling the box mins..maxs, opening by moving along 'slide'
 * (the way and the distance: vec3(0, 3.6f, 0) rises 3.6 m), needing 'key'
 * (0: plain), its slab of 'material' (the game's). Returns its index, -1 if full. */
int doors3_add(Doors3 *ds, Vec3 mins, Vec3 maxs, Vec3 slide, int key, int material);

/* One tick: each door opens for a near body that may pass it, waits, and
 * closes when nobody is in its way; this tick's events replace the last's. */
void doors3_tick(Doors3 *ds, const Door3Body *bodies, int body_count, float dt);

/* True if a body holding 'keys' may pass door 'k'. */
bool doors3_may_pass(const Doors3 *ds, int k, Keys3 keys);

/* How open door 'k' is between the last tick and this one ('alpha' 0..1). */
float doors3_open_between(const Doors3 *ds, int k, float alpha);

/* The offset of door 'k''s slab now (as a mover's). */
Vec3 doors3_offset(const Doors3 *ds, int k);

/* Clips a box's move (centre start..end, half size 'half') by every door in
 * the way, door k numbered first_hit + k, into trace 't' (between
 * brush3_trace_begin and _finish, after the level's brushes). */
void doors3_trace(const Doors3 *ds, Trace3 *t, int first_hit, Vec3 start, Vec3 end, Vec3 half);

/* True if 'p' is inside a door's slab, deeper than 'margin'. */
bool doors3_point_solid(const Doors3 *ds, Vec3 p, float margin);

/* systems/nav3d.h's barrier question: door 'i''s shut box if it is a keyed
 * door (a wall to the walking map). False for a plain door or none. */
bool doors3_barrier(const Doors3 *ds, int i, Vec3 *lo, Vec3 *hi);
