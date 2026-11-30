/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 *
 * It shoots the nearest enemy in sight, steps away from one that comes
 * close, and otherwise walks a round of the room (ROUND below), so the
 * camera scrolls and new enemies meet it far from the gates. Its distances
 * are the bot's own habits, not the game's tuning: a player does not read
 * the tuning file either.
 * ============================================================================= */

#include "game/demo_bot.h"

#include <SDL3/SDL.h>

/* The round it walks, in room cells (col, row): the open lane inside the
 * outer wall (the room in game/world.c). YOUR GAME: its own round. */
static const int ROUND[][2] = { { 3, 2 }, { 32, 2 }, { 32, 19 }, { 3, 19 } };
enum { ROUND_POINTS = (int)(sizeof ROUND / sizeof ROUND[0]), LEG_TICKS = 6 * 60 };

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    for (int a = 0; a < ACTION_COUNT; a++) in->was_down[a] = in->down[a];
    const Vec2 me = w->player.pos;

    /* The nearest enemy, and the nearest one in plain sight (no wall
     * between: tilemap_path_blocked). Both are borrowed looks into the
     * World: never changed or freed. */
    const Enemy *nearest = NULL, *seen = NULL;
    float best = 1.0e9f, best_seen = 1.0e9f;
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        const float d = vec2_length(vec2_sub(e->pos, me));
        if (d < best) { best = d; nearest = e; }
        if (d < best_seen && !tilemap_path_blocked(&w->room, me, e->pos)) { best_seen = d; seen = e; }
    }

    /* On the game-over screen it taps FIRE now and then (to play again);
     * in play it holds FIRE while an enemy is in sight. */
    in->down[ACTION_FIRE] = w->phase == PHASE_GAME_OVER ? (tick % 30) == 0 : seen != NULL;
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];

    /* Walk: away from an enemy that is close, half sideways so it circles;
     * else to the round's point for this stretch of time (a leg every
     * LEG_TICKS: the tick says where it is going, so the bot keeps no state). */
    Vec2 move = vec2(0.0f, 0.0f);
    if (nearest != NULL && best < 420.0f) {
        const Vec2 away = vec2_scale(vec2_sub(me, nearest->pos), 1.0f / SDL_max(best, 1.0f));
        const float turn = ((tick / 180) % 2 == 0) ? 1.0f : -1.0f;   /* circles one way, then the other */
        move = vec2_add(away, vec2_scale(vec2(-away.y, away.x), turn));
    } else {
        const int *cell = ROUND[(tick / LEG_TICKS) % ROUND_POINTS];   /* borrowed: a row of the table */
        const Vec2 to = vec2_sub(tilemap_cell_center(&w->room, cell[0], cell[1]), me);
        if (vec2_length(to) > 40.0f) move = vec2_scale(to, 1.0f / vec2_length(to));
    }
    in->move_x = SDL_clamp(move.x, -1.0f, 1.0f);
    in->move_y = SDL_clamp(move.y, -1.0f, 1.0f);

    /* The mouse on the enemy in sight (camera_to_screen: the room to the
     * screen); with none, it stays where it was, and the player soon aims
     * the way he walks. */
    if (seen != NULL) {
        const Vec2 at = camera_to_screen(&w->camera, seen->pos);
        input_set_mouse(in, at.x, at.y, true, false, false);   /* the left button held: it fires and keeps the mouse "in use" */
    } else {
        input_set_mouse(in, in->mouse_x, in->mouse_y, false, false, false);
    }
}
