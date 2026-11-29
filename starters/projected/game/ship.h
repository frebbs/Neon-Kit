/* =============================================================================
 * game/ship.h: the craft the player chooses on the launch screen
 *
 * The engine's launch screen offers the game's "craft" (its word; a game
 * names it GAME_WORD_CRAFT in game/game_info.h): here two walkers, the
 * first always open, the second earned by an event (ship_unlocked_by). The
 * engine uses ShipType, SHIP_BALANCED, SHIP_COUNT, ship_def (name, about,
 * unlock_text, color, and speed, shot_speed and extra_shots for the launch
 * screen's line of numbers), ship_unlocked_by and ship_draw. The save file
 * keeps the craft earned by position, so the names are the game's.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/events.h"
#include "core/math.h"
#include "render/renderer.h"
#include "render/art.h"

/* YOUR GAME: its craft (the first is always open). */
typedef enum ShipType {
    SHIP_BALANCED,   /* "WALKER" */
    SHIP_FAST,       /* "RUNNER" */
    SHIP_COUNT
} ShipType;

typedef struct ShipDef {
    const char *name;         /* on the launch screen and in the score tables */
    const char *about;        /* one line for the launch screen */
    const char *unlock_text;  /* how to earn it ("" for one that is always open) */
    ArtId       art;          /* its picture, if the file exists */
    Color       color;        /* its neon colour */
    float       speed;        /* x the walking speed: from the tuning file, column per craft */
    float       shot_speed;   /* x the shot's speed (the launch screen prints it) */
    int         extra_shots;  /* the launch screen prints tune.player_shots + this */
} ShipDef;

/* The craft's row (an out-of-range type gives the first one's). The pointer
 * is into a static table: never free it, and read it at once (the next
 * call refreshes its numbers from the tuning file). */
const ShipDef *ship_def(ShipType type);

/* True if event 'e' earns craft 'type' (the runner: reaching wave
 * tune.ship_unlock_wave). Never from a cheated game or the demo. */
bool ship_unlocked_by(ShipType type, const GameEvent *e);

/* Draws craft 'type' centred on 'pos', 'height' units tall, leaning by
 * 'tilt' (-1..1), lit by 'lit' (1 = normal): its picture, or its badge in
 * vectors. 'art' may be NULL. */
void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit);
