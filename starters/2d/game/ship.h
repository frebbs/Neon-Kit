/* =============================================================================
 * game/ship.h: the player's character, and how he is drawn
 *
 * The engine calls what a player chooses on the launch screen a "craft"
 * (ShipType, ShipDef: the launch screen, the save file and the score
 * tables use them). This game has ONE, always open; a game with more adds
 * rows to the enum and the table in ship.c and says in ship_unlocked_by
 * what earns each (sample/game/ship.c has three).
 *
 * The engine uses ShipType, SHIP_BALANCED, SHIP_COUNT, ship_def (name,
 * about, unlock_text, art, color, and speed, shot_speed and extra_shots for
 * the launch screen's line), ship_unlocked_by and ship_draw. player_draw
 * and player_muzzle are this game's own.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/events.h"
#include "core/math.h"
#include "render/art.h"
#include "render/renderer.h"

/* YOUR GAME: your craft (characters, ships, cars), the first always open. */
typedef enum ShipType {
    SHIP_BALANCED,   /* "THE RANGER" */
    SHIP_COUNT
} ShipType;

typedef struct ShipDef {
    const char *name;         /* on the launch screen */
    const char *about;        /* one line under it */
    const char *unlock_text;  /* how to earn it ("" for one that is always open) */
    ArtId       art;          /* its picture, if the game ever has one (render/art.h) */
    Color       color;        /* its neon colour */
    float       speed;        /* x the plain speed: the launch screen prints it */
    float       shot_speed;   /* x the plain shot speed: printed too */
    int         extra_shots;  /* shots in flight on top of tune.player_shots: printed too */
} ShipDef;

/* The craft's row (an out-of-range type gives the first one's). The
 * pointer is into a static table: never free it. */
const ShipDef *ship_def(ShipType type);

/* True if event 'e' earns craft 'type'. With one craft, never. */
bool ship_unlocked_by(ShipType type, const GameEvent *e);

/* engine: draws craft 'type' for the launch screen, centred on 'pos',
 * 'height' units tall, lit by 'lit' (1 = normal). 'tilt' is unused here.
 * 'art' may be NULL. */
void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit);

/* The player as the game draws him, from above: tune.player_size across
 * at 'scale' 1, his gun along 'aim' (length 1), lit by 'lit'. */
void player_draw(Renderer *r, Vec2 pos, Vec2 aim, float scale, float lit);

/* Where the gun's muzzle is: shots leave from here. A pure function of its
 * arguments, so the rules and the drawing always agree. */
Vec2 player_muzzle(Vec2 pos, Vec2 aim);
