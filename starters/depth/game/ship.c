/* =============================================================================
 * game/ship.c: the kit table, how each is earned, its badge (see ship.h)
 * ============================================================================= */
#include "game/ship.h"

#include <stdio.h>   /* snprintf */
#include "core/tuning.h"
#include "game/game_info.h"   /* ship_stats_line */
#include "render/neon.h"

/* Names, words, pictures and colours are design, so they stay in code. Not
 * 'const': row() writes the tuned numbers into the row it hands out. */
static ShipDef SHIPS[SHIP_COUNT] = {
    [SHIP_BALANCED] = { .name = "RANGER", .about = "BALANCED. A GOOD FIRST WALK", .unlock_text = "", .art = ART_KIT,
                        .color = { 0.3f, 0.95f, 1.0f, 1.0f } },
    [SHIP_FAST] = { .name = "RUNNER", .about = "QUICK ON FOOT. LESS HEALTH", .unlock_text = "REACH THE EXIT TO UNLOCK",
                    .art = ART_KIT, .color = { 0.55f, 1.0f, 0.45f, 1.0f } },
};

/* A row with its numbers from the tuning file, so a Debug build's F7 reload shows at once. */
static const ShipDef *row(int i)
{
    ShipDef *p = &SHIPS[i];
    p->speed = tune.kit_speed[i];
    p->health = tune.kit_health[i];
    return p;
}

const ShipDef *ship_def(ShipType type)
{
    return row((type >= 0 && type < SHIP_COUNT) ? (int)type : (int)SHIP_BALANCED);
}

bool ship_unlocked_by(ShipType type, const GameEvent *e)
{
    return !e->cheated && type == SHIP_FAST && e->type == EVT_WAVE_CLEARED;
}

void ship_stats_line(const ShipDef *def, char *text, size_t size)
{
    snprintf(text, size, "HEALTH %d   SPEED %d%%", (int)((float)tune.player_health * def->health + 0.5f), (int)(def->speed * 100.0f + 0.5f));
}

void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit)
{
    const ShipDef *def = ship_def(type);
    const Texture *tex = art_get(art, def->art);   /* NULL until the picture's file exists */
    const Color c = color_scale(def->color, lit);
    (void)tilt;
    if (tex != NULL) {
        renderer_sprite(r, tex, pos, height * (float)tex->width / (float)tex->height, height, 0.0f, c);
        return;
    }
    /* The vector badge: a shield with a ring in it, narrower for the runner. */
    const float a = height * 0.5f, k = type == SHIP_FAST ? 0.8f : 1.0f;
    const Vec2 shield[5] = { { -0.7f * k * a, -0.8f * a }, { 0.7f * k * a, -0.8f * a }, { 0.75f * k * a, 0.1f * a },
                             { 0.0f, 0.95f * a }, { -0.75f * k * a, 0.1f * a } };
    neon_poly(r, shield, 5, pos, 3.0f, c);
    neon_ring(r, vec2(pos.x, pos.y - 0.1f * a), 0.3f * k * a, 16, 3.0f, c);
}
