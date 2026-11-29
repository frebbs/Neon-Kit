/* =============================================================================
 * game/ship.c: the one craft, and the player's figure (see ship.h)
 *
 * The figure is a picture made of parts (render/shape.h): a table of
 * lines, boxes and rings in the shape's own units, drawn at any size by
 * shape_draw. Only the gun turns, so it is a line drawn after the shape.
 * ============================================================================= */

#include "game/ship.h"

#include "core/tuning.h"
#include "render/neon.h"
#include "render/shape.h"

static const Color BODY = { 0.3f, 0.95f, 1.0f, 1.0f };
static const Color DARK = { 0.02f, 0.06f, 0.1f, 1.0f };
static const Color GUN  = { 1.0f, 0.85f, 0.4f, 1.0f };

/* YOUR GAME: your craft's names and colours. 'static const': one table,
 * built into the program, never changed. A design table, not tuning: a
 * game whose craft differ puts these numbers in its tuning file
 * (sample/game/ship.c). */
static const ShipDef SHIPS[SHIP_COUNT] = {
    [SHIP_BALANCED] = {
        .name = "THE RANGER", .about = "WALKS FAST AND SHOOTS STRAIGHT", .unlock_text = "",
        .art = ART_PLAYER, .color = { 0.3f, 0.95f, 1.0f, 1.0f },
        .speed = 1.0f, .shot_speed = 1.0f, .extra_shots = 0,
    },
};

/* YOUR GAME: your player's look. Units: the body's radius is 1, the
 * origin its middle, +y down like the screen. */
static const ShapePart PLAYER_PARTS[] = {
    { SHAPE_FILL, -0.7f, -0.7f, 0.7f, 0.7f, DARK },   /* dark under the outline: it hides what is behind */
    { SHAPE_RING,  0.0f,  0.0f, 1.0f, 0.0f, BODY },   /* the body seen from above */
    { SHAPE_BOX,  -0.35f, -0.35f, 0.35f, 0.35f, BODY },
};
static const Shape PLAYER_SHAPE = { PLAYER_PARTS, (int)(sizeof PLAYER_PARTS / sizeof PLAYER_PARTS[0]) };

const ShipDef *ship_def(ShipType type)
{
    return &SHIPS[(type >= 0 && type < SHIP_COUNT) ? (int)type : (int)SHIP_BALANCED];
}

bool ship_unlocked_by(ShipType type, const GameEvent *e)
{
    (void)type; (void)e;   /* "(void)x": unused on purpose */
    return false;          /* the one craft is always open: nothing to earn */
}

Vec2 player_muzzle(Vec2 pos, Vec2 aim)
{
    return vec2_add(pos, vec2_scale(aim, tune.player_size * 0.9f));
}

void player_draw(Renderer *r, Vec2 pos, Vec2 aim, float scale, float lit)
{
    const float radius = tune.player_size * 0.5f * scale;
    shape_draw(r, &PLAYER_SHAPE, pos, radius, lit, tune.vector_line_width);
    const Vec2 tip = vec2_add(pos, vec2_scale(vec2_sub(player_muzzle(pos, aim), pos), scale));
    neon_line(r, vec2_add(pos, vec2_scale(aim, radius * 0.4f)), tip, tune.vector_line_width * 1.6f, color_scale(GUN, lit));
    renderer_glow(r, pos, radius * 1.2f, color_with_alpha(BODY, 0.2f * lit));
}

void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit)
{
    (void)tilt;
    const Texture *tex = art_get(art, ship_def(type)->art);   /* NULL: no picture (none ships), the vector figure */
    if (tex != NULL) {
        renderer_sprite(r, tex, pos, height, height, 0.0f, color_scale((Color){ 1.0f, 1.0f, 1.0f, 1.0f }, lit));
        return;
    }
    player_draw(r, pos, vec2(1.0f, 0.0f), height / tune.player_size * 0.5f, lit);
}
