/* =============================================================================
 * render/starfield.h: a flat sky of stars streaming past, with shooting
 * stars, comets and dust
 *
 * The space behind a 2D shooter, back to front:
 *   - LAYERS of stars (far ones small, dim and slow, near ones big and
 *     fast) streaming down the screen as the ship flies forward, each star
 *     twinkling on its own rhythm and shifting a little against the ship's
 *     sideways sway (parallax);
 *   - at WARP speed every star stretches into a streak along the flight;
 *   - now and then a SHOOTING STAR, or a COMET drifting slowly across;
 *   - fine DUST rushing past in front.
 *
 * Nothing is stored: every star, shooting star and comet comes from a hash
 * of its number or its time slot, so the same moment always looks the
 * same and it costs no memory. The game keeps the only state (a
 * StarfieldView: how far it has flown, how fast, the sway, the clock) and
 * its own LOOK (a StarfieldStyle: the layers, the colours, the timings),
 * and draws its planets, nebulas and moods around these calls. Moved here
 * from Neon Bulwark's space.
 *
 * Pictures: the stars, comets and dust are drawn with a soft DOT texture
 * (render/art.h's art_dot); with none (a NULL dot) stars are small squares
 * and there are no comets or dust, so it also runs with no art at all.
 * ============================================================================= */
#pragma once

#include "core/math.h"
#include "render/renderer.h"
#include "render/texture.h"

/* One layer of stars. */
typedef struct StarfieldLayer {
    int   count;                /* stars in it                             */
    float speed;                /* x the travel (the nearest layer: 1)     */
    float size_min, size_max;   /* a star's size, game units               */
    float bright;               /* peak alpha                              */
    float parallax;             /* how far it shifts against the sway      */
} StarfieldLayer;

enum { STARFIELD_MAX_LAYERS = 8 };

typedef struct StarfieldStyle {
    Vec2  area;                        /* the screen, game units (stars wrap round it) */
    StarfieldLayer layers[STARFIELD_MAX_LAYERS];
    int   layer_count;
    float margin;                      /* rows of stars above and below the screen     */
    float twinkle_base, twinkle_amp;   /* a star's alpha x (base + amp x a sine)       */
    float streak_from;                 /* speed above which stars stretch (warp)        */
    Color colors[3];                   /* star colours: the most, some, a few           */
    float color_share[2];              /* the first colour below share[0], the second below share[1] */
    /* Shooting stars: time is cut into slots; in about half one streaks
     * from somewhere in the box (from, from + span) along 'vel'. */
    float shoot_slot, shoot_life;
    Vec2  shoot_from, shoot_span, shoot_vel;
    /* Comets: slots too; one crosses in 'life' seconds in a share
     * 'comet_chance' of them, from off one side to off the other. */
    float comet_slot, comet_life, comet_chance;
    /* Dust: 'dust_count' motes, streaking above 'dust_streak_from'. */
    int   dust_count;
    float dust_streak_from;
} StarfieldStyle;

/* What changes as the game runs: the game's own state, passed in each frame. */
typedef struct StarfieldView {
    float travel;   /* distance flown (near-layer units), already blended between ticks */
    float sway;     /* the ship's offset from the middle, smoothed                     */
    float speed;    /* x cruising speed (1 = cruise; warp is ~25)                     */
    float time;     /* seconds: the twinkles, shooting stars and comets               */
    Color tint;     /* every star's colour x this (white: as it is)                   */
} StarfieldView;

/* Neon Bulwark's look, for a 'area'-sized screen: three layers (300 far,
 * 140, 54 near), blue-white stars with some warm and a few red ones, a
 * shooting star in about half of each 6 seconds, a comet in about half of
 * each 90, 36 motes of dust. A game changes what it wants after. */
void starfield_style_default(StarfieldStyle *style, Vec2 area);

/* The stars of every layer. */
void starfield_draw_stars(Renderer *r, const StarfieldStyle *style, const StarfieldView *view, const Texture *dot);

/* The shooting stars of this moment (view->time). */
void starfield_draw_shooting_stars(Renderer *r, const StarfieldStyle *style, const StarfieldView *view);

/* The comet of this moment, if any (nothing without a dot). */
void starfield_draw_comets(Renderer *r, const StarfieldStyle *style, const StarfieldView *view, const Texture *dot);

/* The dust in front (nothing without a dot). */
void starfield_draw_dust(Renderer *r, const StarfieldStyle *style, const StarfieldView *view, const Texture *dot);

/* 'v' folded into 0 .. range (also for negative v). */
float starfield_wrap(float v, float range);
