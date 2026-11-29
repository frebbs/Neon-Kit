/* =============================================================================
 * systems/hazards3d.h: explosive barrels, blasts with falloff, chain reactions
 *
 * A POOL of barrels (Barrel3: a spot, health, a fuse). Hurt to no health, a
 * barrel's FUSE is lit (cfg.shot_fuse); when it runs out the barrel goes off:
 * a BLAST at its middle, cfg.blast_radius wide, cfg.blast_damage at its
 * heart falling in a straight line to none at the rim (hazards3_falloff,
 * measured to the nearest point of a thing's box). A blast in reach of
 * another barrel lights that one's fuse (cfg.chain_delay, longer the farther
 * it was), so a row of barrels goes off one after another, a moment apart.
 *
 * DETERMINISTIC, WHATEVER THE ORDER. Every barrel whose fuse runs out in a
 * tick is taken off the pool FIRST, then each goes off; a fuse is only ever
 * shortened (the nearer blast wins), and a barrel lit this tick waits for
 * the next. So the barrels standing, the fuses and the blasts after a tick
 * do not depend on the order they are in the pool.
 *
 * THE WORLD IS THE GAME'S, through Hazards3World: an optional line test
 * (a wall shelters what is behind it: a barrel behind a wall is not lit),
 * and a DAMAGE callback each blast calls once, with the Blast3: the game
 * hurts its own bodies there (hazards3_damage_to_box gives each its share).
 * EVENTS OUT: lit, blast (this tick's). Pure rules: no drawing, no clock,
 * fixed arrays. The barrels' bodies are boxes: hazards3_trace_box clips a
 * moving box by them (a pmove3 trace), hazards3_ray finds the one a shot
 * meets. Neon FPV's barrels and blasts (game/barrel.c, game/explosion.c),
 * without their effects.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "physics/brush3d.h"
#include "render3d/math3d.h"

enum {
    HAZARDS3_MAX = 64,
    HAZARDS3_EVENTS = 64,
};

typedef struct Barrel3 {
    bool  active;            /* standing (false: gone off, or never placed) */
    Vec3  pos;               /* the middle of its foot, on the floor */
    int   health;
    bool  lit;               /* its fuse burns */
    float fuse;              /* seconds until it goes off, while lit */
    float hurt_flash;        /* 0..1 after a hit, fading (the drawing) */
    int   kind;              /* the game's (a plain or a hazard barrel...) */
} Barrel3;

/* A blast: where, how big, and what caused it. */
typedef struct Blast3 {
    Vec3  pos;
    float radius;
    float damage;            /* at its heart */
    int   barrel;            /* the barrel that went off, -1 for one from hazards3_blast */
    int   source;            /* the game's number for what caused it (hazards3_blast's; a barrel's: -1) */
} Blast3;

typedef enum Hazard3EventKind {
    HAZARD3_EV_LIT,          /* a barrel's fuse started */
    HAZARD3_EV_BLAST,        /* a blast went off */
} Hazard3EventKind;

typedef struct Hazard3Event {
    Hazard3EventKind kind;
    int    barrel;           /* -1: a blast not from a barrel */
    Blast3 blast;            /* BLAST: the blast (LIT: its pos is the barrel's middle) */
} Hazard3Event;

typedef struct Hazards3Config {
    int   health;            /* a barrel's health */
    float half_width;        /* its box: half its width ... */
    float height;            /* ... and its height */
    float blast_radius, blast_damage;
    float shot_fuse;         /* seconds from no health left to the blast */
    float chain_delay;       /* a blast lights a barrel to go off in chain_delay x (0.5 + its distance / the radius) */
} Hazards3Config;

Hazards3Config hazards3_config_default(void);

typedef struct Hazards3 {
    Hazards3Config cfg;
    Barrel3        barrels[HAZARDS3_MAX];
    int            count;
    Hazard3Event   events[HAZARDS3_EVENTS];
    int            event_count;
    int            dropped;
} Hazards3;

/* The game's side. Both callbacks may be NULL (no shelter; nothing hurt). */
typedef struct Hazards3World {
    void *user;
    /* True if nothing solid lies between 'from' and 'to'. */
    bool (*open_line)(void *user, Vec3 from, Vec3 to);
    /* Hurts the game's bodies by blast 'b' (called once a blast). */
    void (*damage)(void *user, const Blast3 *b);
} Hazards3World;

void hazards3_init(Hazards3 *h, const Hazards3Config *cfg);
/* Places a barrel standing at 'foot'; its index, -1 if full. */
int hazards3_add(Hazards3 *h, Vec3 foot, int kind);

/* One tick: this tick's events replace the last's; the flashes fade; the
 * fuses burn; every barrel whose fuse runs out goes off (see above). */
void hazards3_tick(Hazards3 *h, const Hazards3World *w, float dt);

/* 'amount' damage to barrel 'i': at none left its fuse is lit (once). */
void hazards3_hurt(Hazards3 *h, int i, int amount);
/* Lights barrel 'i' to go off in 'seconds' (sooner if it was lit sooner). */
void hazards3_ignite(Hazards3 *h, int i, float seconds);
/* A blast not from a barrel (a rocket): damage and lit barrels as a barrel's. */
void hazards3_blast(Hazards3 *h, const Hazards3World *w, Vec3 pos, float radius, float damage, int source);

/* The middle of barrel 'i' (where its blast starts), and its box. */
Vec3 hazards3_centre(const Hazards3 *h, int i);
void hazards3_box(const Hazards3 *h, int i, Vec3 *lo, Vec3 *hi);

/* 1 at the heart falling to 0 at 'radius'; the distance from 'p' to the box lo..hi (0 inside). */
float hazards3_falloff(float dist, float radius);
float hazards3_box_distance(Vec3 p, Vec3 lo, Vec3 hi);
/* The damage blast 'b' does to a thing in the box lo..hi (rounded; 0 out of reach). */
int hazards3_damage_to_box(const Blast3 *b, Vec3 lo, Vec3 hi);
/* True if the blast's heart sees the box: a clear line to its middle or near its top. */
bool hazards3_reaches(const Hazards3World *w, Vec3 from, Vec3 lo, Vec3 hi);

/* The nearest standing barrel the segment a..b meets: its index, with the
 * share of the way in *t and the face's normal in *normal (either may be NULL); -1 none. */
int hazards3_ray(const Hazards3 *h, Vec3 a, Vec3 b, float *t, Vec3 *normal);
/* Clips a box's move (centre start..end, half size 'half') by every standing
 * barrel's box, barrel i numbered first_hit + i, into trace 't' (between
 * brush3_trace_begin and _finish). */
void hazards3_trace_box(const Hazards3 *h, Trace3 *t, int first_hit, Vec3 start, Vec3 end, Vec3 half);
