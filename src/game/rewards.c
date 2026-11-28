/* =============================================================================
 * game/rewards.c: the names and texts of the weapons, specials and upgrades
 * (see rewards.h). Their NUMBERS are in data/tuning.cfg (upgrade_step,
 * upgrade_max, rapid_extra_shots...); the rules are in world_rewards.c,
 * world_specials.c and world_upgrades.c.
 * ============================================================================= */

#include "game/rewards.h"

/* 'static const char *const': an array (private to this file) of pointers
 * to strings, where neither the pointers nor the strings may be changed. */
static const char *const WEAPON_NAMES[WEAPON_COUNT] = {
    [WEAPON_NONE] = "", [WEAPON_RAPID] = "RAPID", [WEAPON_SPREAD] = "SPREAD", [WEAPON_LANCE] = "LANCE+", [WEAPON_PIERCE] = "PIERCE",
};

static const char *const SPECIAL_NAMES[SPECIAL_COUNT] = {
    [SPECIAL_NONE] = "", [SPECIAL_PRUNE] = "PRUNE WAVE", [SPECIAL_MINE] = "SEED MINE", [SPECIAL_STASIS] = "STASIS",
    [SPECIAL_BURST] = "LUMEN BURST", [SPECIAL_DRONE] = "GUARDIAN", [SPECIAL_ARC] = "ARC", [SPECIAL_SHIELD] = "SHIELD",
};

static const char *const SURGE_NAMES[SURGE_COUNT] = {
    [SURGE_NONE] = "", [SURGE_OVERDRIVE] = "OVERDRIVE", [SURGE_CHAIN] = "CHAIN REACTION", [SURGE_BEAM] = "LANCE STORM", [SURGE_GHOST] = "GHOST FORM",
};

/* The vector font has A-Z 0-9 and - + . : ! < > / % (no apostrophe). */
static const UpgradeDef UPGRADES[UPGRADE_COUNT] = {
    [UPGRADE_SHOT]       = { "EXTRA SHOT",    "ONE MORE SHOT IN FLIGHT" },
    [UPGRADE_SHOT_SPEED] = { "SWIFT SHOT",    "SHOTS FLY FASTER" },
    [UPGRADE_SPEED]      = { "FLEET",         "THE PRUNER MOVES FASTER" },
    [UPGRADE_DASH]       = { "QUICK SLIP",    "THE DASH IS READY SOONER" },
    [UPGRADE_LANCE]      = { "KEEN LANCE",    "FEWER CRYSTALS CHARGE THE LANCE" },
    [UPGRADE_COMBO]      = { "LONG COMBO",    "MORE TIME BETWEEN CUTS" },
    [UPGRADE_LIFE]       = { "NEW GROWTH",    "AN EXTRA LIFE NOW" },
    [UPGRADE_CAPSULES]   = { "LASTING LIGHT", "CAPSULE WEAPONS LAST LONGER" },
    [UPGRADE_LUMENS]     = { "RICH HARVEST",  "LUMENS PAY MORE" },
};

const char *weapon_name(WeaponType type)
{
    return (type >= 0 && type < WEAPON_COUNT) ? WEAPON_NAMES[type] : "";
}

const char *special_name(SpecialType type)
{
    return (type >= 0 && type < SPECIAL_COUNT) ? SPECIAL_NAMES[type] : "";
}

const char *surge_name(SurgeType type)
{
    return (type >= 0 && type < SURGE_COUNT) ? SURGE_NAMES[type] : "";
}

const UpgradeDef *upgrade_def(UpgradeType type)
{
    return &UPGRADES[(type >= 0 && type < UPGRADE_COUNT) ? type : UPGRADE_SHOT];
}
