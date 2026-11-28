/* =============================================================================
 * game/mode.c: the game modes' names and the Daily seed (see mode.h)
 * ============================================================================= */

#include "game/mode.h"

const char *game_mode_name(GameMode mode)
{
    switch (mode) {
    case MODE_CLASSIC: return "CLASSIC";
    case MODE_ENDLESS: return "ENDLESS";
    case MODE_DAILY:   return "DAILY";
    case MODE_COUNT:
    default:           return "?";
    }
}

const char *game_mode_about(GameMode mode)
{
    switch (mode) {
    case MODE_ENDLESS: return "A NEW MAZE OF ROOMS EVERY TIME. WITH CHESTS";
    case MODE_DAILY:   return "THE DAILY MAZE: THE SAME FOR EVERYONE";
    case MODE_CLASSIC:
    case MODE_COUNT:
    default:           return "THREE HAND-MADE ROOMS IN TURN";
    }
}

Uint64 game_mode_daily_seed(int date)
{
    /* An integer hash ("splitmix64"'s mixing steps): multiply and fold the
     * high bits down a few times, so 20261128 and 20261129 give seeds with
     * nothing in common. */
    Uint64 x = (Uint64)(Uint32)date * 0x9E3779B97F4A7C15ull;
    x ^= x >> 31;
    x *= 0xBF58476D1CE4E5B9ull;
    x ^= x >> 29;
    x *= 0x94D049BB133111EBull;
    x ^= x >> 32;
    return x;
}
