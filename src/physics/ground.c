/* =============================================================================
 * physics/ground.c: the height-map ground and the bodies on it (see ground.h)
 * ============================================================================= */

#include "physics/ground.h"

#include <SDL3/SDL.h>
#include "render/neon.h"

/* The distance between two points of the surface. */
static float spacing(const Ground *g)
{
    return g->width / (float)(GROUND_POINTS - 1);
}

void ground_flat(Ground *g, float width, float y)
{
    g->width = width;
    for (int i = 0; i < GROUND_POINTS; i++) g->y[i] = y;
}

void ground_raise(Ground *g, float x0, float x1, float height, float ramp)
{
    const float step = spacing(g);
    for (int i = 0; i < GROUND_POINTS; i++) {
        const float x = (float)i * step;
        /* How far outside [x0, x1] this point is; 0 inside. */
        const float outside = x < x0 ? x0 - x : x > x1 ? x - x1 : 0.0f;
        float k = 1.0f;                       /* the share of 'height' this point gets */
        if (outside > 0.0f) {
            if (ramp <= 0.0f || outside >= ramp) continue;
            k = 1.0f - outside / ramp;
            k = k * k * (3.0f - 2.0f * k);    /* "smoothstep": the ramp eases in and out, no sharp corner */
        }
        g->y[i] -= height * k;                /* minus: up the screen is a smaller y */
    }
}

float ground_y_at(const Ground *g, float x)
{
    const float at = x / spacing(g);          /* which point, as a fraction: 2.25 = a quarter of the way from point 2 to 3 */
    if (at <= 0.0f) return g->y[0];
    if (at >= (float)(GROUND_POINTS - 1)) return g->y[GROUND_POINTS - 1];
    const int i = (int)at;                    /* the point to the left (the cast drops the fraction) */
    return lerpf(g->y[i], g->y[i + 1], at - (float)i);
}

void body_step(Body *b, const Ground *g, const BodyMove *m, float dt)
{
    b->prev_pos = b->pos;
    const bool was_on_ground = b->on_ground;

    /* Sideways first. The ground at the new place may be higher than the
     * feet: a slope. Up to max_climb it is walked up (the landing below
     * lifts the body onto it); steeper than that it is a wall. */
    const float feet_y = b->pos.y + m->feet;
    float nx = clampf(b->pos.x + b->vel.x * dt, m->min_x, m->max_x);
    const float rise = feet_y - ground_y_at(g, nx);          /* > 0: the ground there is above the feet */
    if (rise > m->max_climb * SDL_fabsf(nx - b->pos.x) + 0.5f) nx = b->pos.x;
    b->pos.x = nx;

    /* Then down. Gravity adds to the falling speed every step (that is what
     * makes a jump an arc), up to max_fall. */
    b->vel.y = SDL_min(b->vel.y + m->gravity * dt, m->max_fall);
    b->pos.y += b->vel.y * dt;
    const float surface = ground_y_at(g, b->pos.x);
    const float gap = surface - (b->pos.y + m->feet);        /* > 0: the feet are above the ground */
    const bool landed = gap <= 0.0f;
    /* Walking downhill the ground drops away a little each step: stay on it
     * instead of hopping down it (but never while rising in a jump). */
    const bool followed = was_on_ground && b->vel.y >= 0.0f && gap <= m->snap;
    b->on_ground = landed || followed;
    if (b->on_ground) {
        b->pos.y = surface - m->feet;
        b->vel.y = 0.0f;
    }
}

void ground_draw(const Ground *g, Renderer *r, float bottom, Color line, Color fill, float line_width)
{
    const float step = spacing(g);
    for (int i = 0; i + 1 < GROUND_POINTS; i++) {
        /* One stretch of ground: a four-sided slab from the surface down to
         * 'bottom', drawn as two triangles, and the surface line over it. */
        const Vec2 a = vec2((float)i * step, g->y[i]), b = vec2((float)(i + 1) * step, g->y[i + 1]);
        renderer_triangle(r, a, b, vec2(b.x, bottom), fill);
        renderer_triangle(r, a, vec2(b.x, bottom), vec2(a.x, bottom), fill);
        neon_line(r, a, b, line_width, line);
    }
}
