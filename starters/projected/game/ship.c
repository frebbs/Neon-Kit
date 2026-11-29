/* =============================================================================
 * game/ship.c: the craft table, how each is earned, and its badge (see ship.h)
 * ============================================================================= */

#include "game/ship.h"

#include "core/tuning.h"
#include "render/neon.h"

/* Names, texts and colours: design, so they stay in code. Not 'const':
 * ship_def writes the tuned numbers into the row it hands out. */
static ShipDef SHIPS[SHIP_COUNT] = {
    [SHIP_BALANCED] = { .name = "WALKER", .about = "ONE PAIR OF EYES. ONE GUN", .unlock_text = "",
                        .art = ART_SHIP_A, .color = { 0.3f, 0.95f, 1.0f, 1.0f }, .shot_speed = 1.0f },
    [SHIP_FAST] = { .name = "RUNNER", .about = "QUICKER ON ITS FEET", .unlock_text = "REACH WAVE 3 TO UNLOCK",   /* tune.ship_unlock_wave */
                    .art = ART_SHIP_A, .color = { 0.55f, 1.0f, 0.45f, 1.0f }, .shot_speed = 1.0f },
};

const ShipDef *ship_def(ShipType type)
{
    ShipDef *p = &SHIPS[(type >= 0 && type < SHIP_COUNT) ? type : SHIP_BALANCED];
    p->speed = tune.ship_speed[p - SHIPS];   /* pointer minus array: the row's number */
    return p;
}

bool ship_unlocked_by(ShipType type, const GameEvent *e)
{
    if (e->cheated) return false;
    /* YOUR GAME: which event earns each craft after the first. */
    return type == SHIP_FAST && e->type == EVT_WAVE_STARTED && e->wave >= tune.ship_unlock_wave;
}

void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit)
{
    const ShipDef *def = ship_def(type);
    const Texture *tex = art_get(art, def->art);
    const Color c = color_scale(def->color, lit);
    if (tex != NULL) {
        renderer_sprite(r, tex, pos, height * (float)tex->width / (float)tex->height, height, tilt * 0.2f, c);
        return;
    }
    /* The badge: a ring round a crosshair; the runner's ring is a diamond. */
    const float a = height * 0.5f;
    neon_ngon(r, pos, a * 0.8f, type == SHIP_FAST ? 4 : 24, 0.0f, tune.line_width * 2.0f, c);
    renderer_line(r, vec2(pos.x - a, pos.y), vec2(pos.x + a, pos.y), tune.line_width * 2.0f, c);
    renderer_line(r, vec2(pos.x, pos.y - a), vec2(pos.x, pos.y + a), tune.line_width * 2.0f, c);
}
