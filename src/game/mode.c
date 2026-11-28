/* =============================================================================
 * game/mode.c: the names of the game modes (see mode.h)
 * ============================================================================= */

#include "game/mode.h"

const char *game_mode_name(GameMode mode)
{
    switch (mode) {
    case MODE_CLASSIC: return "CLASSIC";
    case MODE_ENDLESS: return "ENDLESS";
    case MODE_DAILY:   return "DAILY";
    default:           return "?";
    }
}
