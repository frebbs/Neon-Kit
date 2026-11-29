/* =============================================================================
 * game/howto_pages.c: the words of HOW TO PLAY
 *
 * The screen is the engine's (states/howto.h); the pages are the game's. The
 * words use only the vector font's characters (A-Z 0-9 - + . : ! < > / %
 * and space); a test checks.
 * YOUR GAME: its own pages.
 * ============================================================================= */
#include "states/howto.h"

#define KEYS { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false
#define WHITE { 1.0f, 1.0f, 1.0f, 1.0f }

static const HowtoPage PAGES[] = {
    { "CONTROLS", "THE MOUSE LOOKS ROUND", { 0.3f, 0.9f, 1.0f, 1.0f }, 4, {
        { ART_COUNT, KEYS, "MOUSE", "LOOK. THE LEFT BUTTON FIRES" },
        { ART_COUNT, KEYS, "W A S D", "WALK AND STEP ASIDE" },
        { ART_COUNT, KEYS, "SPACE", "JUMP. CTRL OR C CROUCHES" },
        { ART_COUNT, KEYS, "ARROWS", "LOOK WITHOUT A MOUSE" },
    } },
    { "THE WAY OUT", "TAKE THE KEY. REACH THE GREEN PAD", { 1.0f, 0.35f, 0.3f, 1.0f }, 3, {
        { ART_KEY, WHITE, { 1.0f, 0.2f, 0.15f, 1.0f }, true, "THE RED KEY", "IT OPENS THE RED DOOR TO THE YARD" },
        { ART_COUNT, KEYS, "BARRELS", "SHOOT ONE AND STAND BACK" },
        { ART_WALKER, WHITE, { 0.6f, 1.0f, 0.5f, 1.0f }, false, "WALKERS", "THEY WANDER UNTIL THEY SEE YOU" },
    } },
};

const HowtoPage *game_howto_pages(int *count)
{
    *count = (int)(sizeof PAGES / sizeof PAGES[0]);   /* bytes of the table / bytes of one page */
    return PAGES;
}
