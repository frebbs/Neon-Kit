/* =============================================================================
 * game/ship.c: the three figures, how each is earned, and the stick man's
 * shape (see ship.h)
 * ============================================================================= */

#include "game/ship.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "render/neon.h"

/* Names, texts and colours: design, so they stay in code. Not 'const':
 * SHIPS_row() writes the tuned numbers into the row it hands out. */
static ShipDef SHIPS[SHIP_COUNT] = {
    [SHIP_BALANCED] = {
        .name = "THE RUNNER", .about = "BALANCED ALL-ROUNDER", .unlock_text = "",
        .art = ART_PLAYER_A, .color = { 0.3f, 0.95f, 1.0f, 1.0f },
    },
    [SHIP_FAST] = {
        .name = "THE SPRINTER", .about = "QUICK AND SMALL. SLOWER SHOTS", .unlock_text = "REACH WAVE 5 TO UNLOCK",   /* the wave is tune.ship_unlock_wave: keep the two in step */
        .art = ART_PLAYER_B, .color = { 0.55f, 1.0f, 0.45f, 1.0f },
    },
    [SHIP_HEAVY] = {
        .name = "THE HEAVY", .about = "SLOW AND BIG. MORE SHOTS", .unlock_text = "REACH WAVE 10 TO UNLOCK",        /* twice tune.ship_unlock_wave */
        .art = ART_PLAYER_C, .color = { 1.0f, 0.65f, 0.25f, 1.0f },
    },
};

/* A row of SHIPS with its numbers filled in from the tuning file, so the
 * code never reads a stale copy (F7 reloads the file while playing). Every
 * use of the table goes through here. */
static const ShipDef *SHIPS_row(int i)
{
    ShipDef *p = &SHIPS[i];
    p->speed       = tune.ship_speed[i];
    p->shot_speed  = tune.ship_shot_speed[i];
    p->hit_radius  = tune.ship_hit_radius[i];
    p->draw_scale  = tune.ship_draw_scale[i];
    p->extra_shots = tune.ship_extra_shots[i];
    return p;
}

const ShipDef *ship_def(ShipType type)
{
    return SHIPS_row((type >= 0 && type < SHIP_COUNT) ? (int)type : (int)SHIP_BALANCED);
}

bool ship_unlocked_by(ShipType type, const GameEvent *e)
{
    if (e->cheated || e->type != EVT_WAVE_STARTED) return false;
    switch (type) {
    case SHIP_FAST:  return e->wave >= tune.ship_unlock_wave;
    case SHIP_HEAVY: return e->wave >= tune.ship_unlock_wave * 2;
    case SHIP_BALANCED:
    case SHIP_COUNT:
    default:         return false;
    }
}

/* ---- The stick man ---------------------------------------------------------
 * Every measure is a share of his height 'h', around his middle at (0, 0),
 * +y down the screen:
 *
 *        O        head: a circle, centre at y = -0.36 h
 *       /|=--     shoulder at y = -0.18 h: both arms reach to the gun,
 *        |        which points along 'aim'
 *       / \      hip at y = +0.12 h, feet at y = +0.5 h
 */
static const float HEAD_Y = -0.36f, HEAD_R = 0.13f, SHOULDER_Y = -0.18f, HIP_Y = 0.12f, FOOT_Y = 0.5f;
static const float GRIP = 0.30f;      /* shoulder to the hand on the gun */
static const float BARREL = 0.26f;    /* the hand to the muzzle */

Vec2 stickman_muzzle(Vec2 pos, float height, Vec2 aim)
{
    Vec2 shoulder = vec2(pos.x, pos.y + SHOULDER_Y * height);
    return vec2_add(shoulder, vec2_scale(aim, (GRIP + BARREL) * height));
}

void stickman_draw(Renderer *r, ShipType type, Vec2 pos, float height, Vec2 aim, float stride, float lit)
{
    const float h = height, width = tune.vector_line_width;
    const Color c = color_scale(ship_def(type)->color, lit);
    const Color gun = color_scale((Color){ 1.0f, 0.9f, 0.5f, 1.0f }, lit * 1.3f);

    /* The head: a ring of short lines (neon_poly joins the last point to the first). */
    enum { HEAD_POINTS = 12 };
    Vec2 head[HEAD_POINTS];
    for (int i = 0; i < HEAD_POINTS; i++) {
        const float a = (float)i / (float)HEAD_POINTS * 2.0f * SDL_PI_F;
        head[i] = vec2(SDL_cosf(a) * HEAD_R * h, SDL_sinf(a) * HEAD_R * h);
    }
    neon_poly(r, head, HEAD_POINTS, vec2(pos.x, pos.y + HEAD_Y * h), width, c);

    /* The body, then the legs: the feet swing opposite ways with the stride. */
    const Vec2 neck = vec2(pos.x, pos.y + (HEAD_Y + HEAD_R) * h), hip = vec2(pos.x, pos.y + HIP_Y * h);
    const float swing = SDL_sinf(stride) * 0.16f * h;
    neon_line(r, neck, hip, width, c);
    neon_line(r, hip, vec2(pos.x - 0.12f * h + swing, pos.y + FOOT_Y * h), width, c);
    neon_line(r, hip, vec2(pos.x + 0.12f * h - swing, pos.y + FOOT_Y * h), width, c);

    /* The arms and the gun. One arm goes straight to the grip; the other
     * holds the barrel a little further along, from a lower shoulder point,
     * so the two read as two arms. */
    const Vec2 shoulder = vec2(pos.x, pos.y + SHOULDER_Y * h);
    const Vec2 hand   = vec2_add(shoulder, vec2_scale(aim, GRIP * h));
    const Vec2 muzzle = stickman_muzzle(pos, h, aim);
    neon_line(r, shoulder, hand, width, c);
    neon_line(r, vec2(shoulder.x, shoulder.y + 0.07f * h), vec2_add(hand, vec2_scale(aim, BARREL * 0.4f * h)), width, c);
    neon_line(r, hand, muzzle, width * 1.6f, gun);
    renderer_glow(r, pos, h * 0.28f, color_with_alpha(c, 0.25f));
}

void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit)
{
    (void)tilt;   /* "(void)x" tells the compiler "unused on purpose" */
    const ShipDef *def = ship_def(type);
    const float h = height * def->draw_scale;
    const Texture *tex = art_get(art, def->art);
    if (tex != NULL) {   /* a picture, once the game has art */
        const Color white = { 1.0f, 1.0f, 1.0f, 1.0f };
        renderer_sprite(r, tex, pos, h * (float)tex->width / (float)tex->height, h, 0.0f, color_scale(white, lit));
        return;
    }
    stickman_draw(r, type, pos, h, vec2(1.0f, 0.0f), 0.0f, lit);
}
