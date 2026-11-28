/* =============================================================================
 * game/coil.h: the Coils (chains of light that wind down through the thicket)
 *
 * A Coil is a chain of SEGMENTS led by a HEAD. It moves one cell at a time:
 * sideways along its row until the next cell is blocked (a crystal or the
 * edge of the field), then one row down and back the other way. If the cell
 * it would drop into holds a crystal, it TURNS EARLY: diagonally down into
 * the cell one column back (if that is free), so the thicket shapes its
 * path. Above the root zone it only ever goes down, so it never circles in
 * one place. In the root
 * zone it bounces between the zone's top and the bottom row instead of
 * leaving. Every segment simply moves into the cell the one in front of it
 * just left, so the body follows the head's path exactly.
 *
 * MEMORY: all segments of a wave live in ONE array (segs). A Coil is a SLICE
 * of it: 'first' and 'count'. Shooting a segment out of the middle doesn't
 * copy or move anything: the piece in front keeps the slice before the hole,
 * and the piece behind becomes a NEW Coil whose slice starts after it. Its
 * first segment is now a head. Indices instead of pointers, a fixed array
 * instead of malloc.
 *
 * TIMING: each Coil has its own clock. Its 'progress' runs 0..1 between two
 * of its steps; drawing interpolates each segment from its last cell to its
 * current one, so the motion is smooth although the rules are cell-based.
 *
 * TYPES (M7): every Coil has a CoilType. A plain Coil follows the rules
 * above. An ARMOURED Coil's head wears a plate that takes hits first
 * (world_coils.c). A PHASE Coil has a wave of light running down it, and the
 * segments under the wave are GHOSTS that shots pass through
 * (coil_segment_ghost). A ROOT Coil passes THROUGH crystals and threads
 * and only turns at the field's edges (and blights what it passes through:
 * world_coils.c). Both pieces of a cut Coil keep its type.
 *
 * OVERLAP: Coils don't see each other. Two Coils (or the two pieces of a
 * split one) may pass through the same cell; only crystals and the field's
 * edges block a Coil (DESIGN.md 8).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/math.h"
#include "game/grid.h"

enum {
    COIL_SEG_MAX = 256,   /* segments in one wave, all Coils together */
    COIL_MAX     = 64,    /* Coils alive at once (every split makes one) */
};

/* What a segment is. Plain Coils are all SEG_PLAIN; the Lattice Wyrm
 * (Glasswood's guardian, world_guardian.c) alternates armour PLATES, which
 * shots glance off, and CORES, its weak points. */
typedef enum SegKind { SEG_PLAIN, SEG_PLATE, SEG_CORE } SegKind;

/* The kinds of Coil (see TYPES above). Stored in Coil.type as a byte. */
typedef enum CoilType { COIL_PLAIN, COIL_ARMOURED, COIL_PHASE, COIL_ROOT, COIL_TYPE_COUNT } CoilType;

typedef struct CoilSegment {
    int  col, row;            /* the cell it is in (or moving into) */
    int  prev_col, prev_row;  /* the cell it came from (for drawing between steps) */
    int  dir_x;               /* -1 / +1: which way it travels along a row */
    int  dir_y;               /* +1 down, -1 up (only ever up inside the root zone) */
    Uint8 kind;               /* a SegKind */
    Uint8 armour;             /* a Wyrm HEAD or an Armoured Coil's: hits it can still take (the last one destroys it) */
    bool  crowned;            /* a Wyrm head that has had its armour (a new head after a cut gets it once) */
    bool alive;               /* false once shot */
} CoilSegment;

typedef struct Coil {
    int   first, count;       /* its slice of CoilField.segs; segs[first] is the head */
    bool  active;
    /* Each Coil keeps its OWN clock, so one can be faster than the others
     * (frenzied, a grove's pace). Both pieces of a split keep the clock and
     * speed the Coil had. */
    float progress;           /* 0..1 towards this Coil's next step */
    float speed;              /* times the field's steps_per_second (1 = normal) */
    float frenzy;             /* seconds left FRENZIED (its head touched blight): x tune.frenzy_speed */
    Uint8 type;               /* a CoilType; the piece cut off a Coil keeps it */
    float phase_clock;        /* seconds this Coil has lived: where a Phase Coil's ghost wave is */
} Coil;

typedef struct CoilField {
    CoilSegment segs[COIL_SEG_MAX];
    int         seg_used;     /* slots handed out this wave */
    Coil        coils[COIL_MAX];
    float       steps_per_second;   /* the base pace; each Coil's 'speed' multiplies it */
} CoilField;

/* What happened when a segment was shot (coil_shoot). */
typedef struct CoilHit {
    bool hit;                 /* false: nothing there */
    bool head;                /* it was a Coil's head */
    bool split;               /* the Coil was cut in two (a middle segment) */
    int  col, row;            /* the cell the segment was in: a crystal grows there */
    Vec2 pos;                 /* where it was on screen */
    int  type;                /* the CoilType of the Coil it belonged to */
    int  behind;              /* the segment that is now the head of the piece BEHIND the hole, or -1 */
} CoilHit;

/* Empties the field (a new wave). */
void coil_field_clear(CoilField *f, float steps_per_second);

/* Adds a Coil of 'length' segments entering on 'row' from the left
 * (side = +1, moving right) or the right (side = -1). The body starts
 * outside the field and follows the head in. False if there's no room. */
bool coil_spawn(CoilField *f, int length, int row, int side);

/* The same for a Coil of a given type (coil_spawn makes a plain one). */
bool coil_spawn_type(CoilField *f, int length, int row, int side, CoilType type);

/* One tick. Returns how many heads turned back at the bottom row this tick
 * (the World's Rootline rule sprouts a crystal for each). */
int  coil_update(CoilField *f, const Grid *g, float dt);

/* Segments still alive, all Coils together. 0 = the wave is cleared. */
int  coil_segments_alive(const CoilField *f);

/* True if any living segment is inside the root zone. */
bool coil_in_root_zone(const CoilField *f);

/* Where segment 'index' is: between its last cell and its current one,
 * 'progress' (0..1, its Coil's progress) of the way. */
Vec2 coil_segment_pos(const CoilField *f, int index, float progress);

/* The first living segment whose centre is within 'radius' of 'p', or -1. */
int  coil_segment_at(const CoilField *f, Vec2 p, float radius);

/* True if segment 'index' is a GHOST right now: part of a Phase Coil and
 * under its wave of light. Of every tune.phase_wave_period segments,
 * tune.phase_wave_width are ghosts, and the band runs from the head towards
 * the tail at tune.phase_wave_speed segments a second. */
bool coil_segment_ghost(const CoilField *f, int index);

/* Like coil_segment_at, but ghosts are skipped: what a SHOT can hit. (The
 * Pruner, a bloom's burst and the lance still touch a ghost.) */
int  coil_segment_at_solid(const CoilField *f, Vec2 p, float radius);

/* Shoots segment 'index' (from coil_segment_at): removes it and cuts its
 * Coil there. The caller grows the crystal and scores. */
CoilHit coil_shoot(CoilField *f, int index);

/* The active Coil segment 'index' belongs to, or NULL. */
Coil *coil_of(CoilField *f, int index);

/* True if segs[index] is the head of an active Coil. */
bool coil_is_head(const CoilField *f, int index);
