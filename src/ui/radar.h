/* =============================================================================
 * ui/radar.h: a round radar centred on the player's craft, for a 3D game
 *
 * The craft is at the middle with its nose up the screen. Each thing is
 * placed by where it is from the craft IN THE CRAFT'S OWN AXES (a Basis3,
 * render3d/orient3d.h: basis3_to_local): to its right is right on the
 * radar, ahead is up. A STALK from the blip shows how far above or below
 * the craft it is. Things beyond the radar's range sit on its rim, in
 * their direction, so nothing is lost off the edge.
 *
 * The parts, drawn in the order the game calls them:
 *   radar_begin    a dark glow behind it, the rim and a ring at half range
 *   radar_segment  a line of the world (a station's ring, a coast), drawn
 *                  where both ends are inside
 *   radar_blips    the things (ui/blip.h), with their stalks
 *   radar_marker   the craft's arrowhead at the middle
 * The look (colours, widths, ring segments) is the game's RadarStyle; the
 * size and range come from its numbers.
 *
 * A Radar is a small value made by radar_begin each frame (where it is,
 * the craft's place and axes, copied); nothing is kept between frames.
 * The orbit example's radar made general, vertex for vertex.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "render/renderer.h"
#include "render3d/orient3d.h"
#include "ui/blip.h"

typedef struct RadarStyle {
    float radius;          /* screen units */
    float range;           /* world units at the rim */
    Color back;            /* the glow behind, 'back_scale' x radius wide */
    float back_scale;
    Color rim;             /* the outer ring */
    float rim_width;
    int   rim_segments;
    Color inner;           /* the ring at half the range */
    float inner_width;
    int   inner_segments;
    float stalk_width;     /* a blip's stalk: its blip's colour times 'stalk_dim' */
    float stalk_dim;
    float stalk_max;       /* the longest stalk, a share of the radius */
    Color marker;          /* the craft's arrowhead: a nose 'marker_nose' up, wings 'marker_wing' out and down */
    float marker_width;
    float marker_nose, marker_wing;
} RadarStyle;

typedef struct Radar {
    Vec2   centre;
    float  radius;
    float  scale;    /* screen units per world unit: radius / range */
    Vec3   pos;      /* the craft */
    Basis3 basis;    /* its axes (a copy) */
} Radar;

/* Sets '*rd' up at 'centre' for a craft at 'pos' turned as '*basis' (read
 * during the call only) and draws the glow and the rings. */
void radar_begin(Radar *rd, Renderer *r, Vec2 centre, Vec3 pos, const Basis3 *basis, const RadarStyle *style);

/* Where the world point 'p' is on the radar, not kept inside the rim; its
 * place in the craft's axes goes to '*local' (may be NULL). */
Vec2 radar_point(const Radar *rd, Vec3 p, Vec3 *local);

/* The world segment a..b as a line on the radar, if both ends are inside. */
void radar_segment(const Radar *rd, Renderer *r, Vec3 a, Vec3 b, float width, Color color);

/* The blips: each a square at its place (on the rim if beyond the range),
 * with its stalk drawn first. */
void radar_blips(const Radar *rd, Renderer *r, const HudBlip *blips, int count, const RadarStyle *style);

/* The craft's arrowhead at the middle. */
void radar_marker(const Radar *rd, Renderer *r, const RadarStyle *style);
