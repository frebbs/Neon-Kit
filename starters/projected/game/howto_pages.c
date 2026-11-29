/* =============================================================================
 * game/howto_pages.c: the words of HOW TO PLAY
 *
 * The screen is the engine's (states/howto.c); the pages are the game's. The
 * words may only use the vector font's characters (A-Z 0-9 - + . : ! < > /
 * % and space: no commas or apostrophes); the game's test checks.
 * ============================================================================= */

#include "states/howto.h"

/* YOUR GAME: its pages. Each line: a picture (ART_COUNT: none), two colours, a name and what it means. */
static const HowtoPage PAGES[] = {
    { "CONTROLS", "KEYS AND WHAT THEY DO", { 0.3f, 0.9f, 1.0f, 1.0f }, 4, {
        { ART_COUNT, { 1, 1, 1, 1 }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "MOUSE", "LOOK. THE ARROWS LOOK TOO" },
        { ART_COUNT, { 1, 1, 1, 1 }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "WASD", "WALK" },
        /* KEYS rows (HOWTO_KEYS_OF): the keys bound to the action now, after any rebinding. */
        { HOWTO_KEYS_OF(ACTION_FIRE), { 1, 1, 1, 1 }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "", "FIRE" },
        { HOWTO_KEYS_OF(ACTION_MENU), { 1, 1, 1, 1 }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "", "PAUSE. SETTINGS CHANGES THE KEYS" },
    } },
    { "THE GAME", "WHAT IS ON THE FIELD", { 1.0f, 0.3f, 0.85f, 1.0f }, 2, {
        { ART_COUNT, { 1, 1, 1, 1 }, { 1.0f, 0.3f, 0.85f, 1.0f }, false, "DRONE", "ONE SHOT BRINGS IT DOWN. DO NOT LET IT TOUCH YOU" },
        { ART_COUNT, { 1, 1, 1, 1 }, { 0.3f, 0.75f, 1.0f, 1.0f }, false, "PILLAR", "IT STOPS YOU AND YOUR SHOTS" },
    } },
};

const HowtoPage *game_howto_pages(int *count)
{
    *count = (int)(sizeof PAGES / sizeof PAGES[0]);   /* bytes of the table / bytes of one page */
    return PAGES;   /* the array's name turns into a pointer to its first page */
}
