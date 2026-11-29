/* =============================================================================
 * ui/reticle.h: the target-lock sight of a 3D game
 *
 * While a target lock builds (physics/aim3d.h's Aim3Lock), four corner
 * BRACKETS close in on the target's place on the screen; once it is locked
 * they take the locked colour, and a word may show under them ("LOCK").
 * The LEAD RING is where to point the guns so a shot meets the target
 * (the lock's solution, at the target's distance).
 *
 * The game projects the points through its own camera (View3, or View3R
 * for one that rolls) and picks the brackets' size: these draw on the
 * screen. The colours, widths, the word and the ring are its ReticleStyle.
 *   reticle_progress    the share of the lock built, 0..1
 *   reticle_lead_point  the world point the lead ring marks
 *   reticle_brackets    the four corners (and the word once locked)
 *   reticle_lead        the ring
 * The orbit example's lock sight and Neon Skimmer's made general: each
 * style draws the vertices its game drew.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "physics/aim3d.h"
#include "render/renderer.h"

typedef struct ReticleStyle {
    Color       seeking, locked;   /* the brackets while the lock builds, and once it holds */
    float       width;             /* the brackets' lines */
    float       arm;               /* each bracket's arms, a share of 'half' */
    bool        neon;              /* true: glowing neon lines (render/neon.h); false: plain renderer lines */
    const char *word;              /* under the brackets once locked, or NULL */
    float       word_size, word_gap;   /* its size, and its gap below the brackets */
    Color       lead;              /* the lead ring */
    float       lead_radius, lead_width;
    int         lead_segments;
    bool        lead_neon;         /* neon_ring, else neon_ring_plain */
} ReticleStyle;

/* How far the lock has built: held / need (need at least 0.01 s), 0..1. */
float reticle_progress(const Aim3Lock *lock, float need);

/* The world point the lead ring marks: from 'from' along the lock's
 * solution 'aim' (length 1) as far as the target at 'at' is. */
Vec3 reticle_lead_point(Vec3 from, Vec3 at, Vec3 aim);

/* Four corner brackets round 'at' (screen), 'half' from it each way, in
 * the locked or the seeking colour, and the style's word under them when
 * locked. */
void reticle_brackets(Renderer *r, Vec2 at, float half, bool locked, const ReticleStyle *style);

/* The lead ring at 'at' (screen). */
void reticle_lead(Renderer *r, Vec2 at, const ReticleStyle *style);
