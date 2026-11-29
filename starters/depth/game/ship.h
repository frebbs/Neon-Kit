/* =============================================================================
 * game/ship.h: the KIT a game starts with (the engine's "craft"; this
 * game's word is KIT, GAME_WORD_CRAFT in game/game_info.h)
 *
 * The launch screen offers SHIP_COUNT of them; the first is always open, the
 * others are earned (ship_unlocked_by): here a RUNNER, quicker on foot with
 * less health, opened by reaching the exit. Their numbers are tuned (a
 * column per kit: kit_speed, kit_health in data/tuning.cfg). The engine uses
 * ShipType, SHIP_BALANCED, SHIP_COUNT, ship_def (name, about, unlock_text,
 * color), ship_unlocked_by and ship_draw.
 * YOUR GAME: its own kits (a type, a row in game/ship.c, a column in the tuning).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/events.h"
#include "core/math.h"
#include "render/art.h"
#include "render/renderer.h"

typedef enum ShipType {
    SHIP_BALANCED,   /* "RANGER": always open */
    SHIP_FAST,       /* "RUNNER": opened by reaching the exit */
    SHIP_COUNT
} ShipType;

typedef struct ShipDef {
    const char *name;
    const char *about;
    const char *unlock_text;
    ArtId       art;
    Color       color;
    /* Filled in from the tuning file every time the row is read: */
    float speed;     /* x the walking speed */
    float health;    /* x tune.player_health */
} ShipDef;

/* A kit's row (an out-of-range type gives the first): a static table, never freed. */
const ShipDef *ship_def(ShipType type);

/* True if event 'e' earns kit 'type' (never from a cheated game or the demo). */
bool ship_unlocked_by(ShipType type, const GameEvent *e);

/* Draws kit 'type''s badge centred on 'pos', 'height' units tall (its picture if 'art' has one). */
void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit);
