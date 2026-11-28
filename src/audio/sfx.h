/* =============================================================================
 * audio/sfx.h: sound effect IDs and the built-in retro synthesiser
 *
 * Instead of loading recorded sound files, every effect is GENERATED when the
 * game starts, from a handful of numbers: a waveform, a pitch sweep, a volume
 * envelope and a filter. That's how early-80s arcade sound chips worked, and
 * it's the idea behind tools like "sfxr". It suits the neon-retro look, needs
 * no asset files, and a sound is easy to tweak by changing a number.
 *
 * This file has no SDL audio calls, so the game rules (which only need the
 * SfxId names) and the tests can include it without opening a sound device.
 * ============================================================================= */
#pragma once

#include <stdbool.h>

/* One entry per sound the game can play. */
typedef enum SfxId {
    SFX_ENEMY_EXPLODE,
    SFX_PLAYER_EXPLODE,
    SFX_WAVE_START,
    SFX_WAVE_CLEAR,
    SFX_MENU_MOVE,        /* menu selection moved / value changed */
    SFX_MENU_SELECT,      /* menu item confirmed */
    SFX_ACHIEVEMENT,      /* jingle for an unlocked achievement */
    SFX_BLAST,            /* a deep blast: a bloom bursts, an Elite or a mine goes */
    SFX_BOSS_ALARM,       /* a boss arrives / gets angrier: a two-tone siren */
    /* M9 power-ups */
    SFX_PICKUP_DROP,      /* a capsule dropped: a soft two-note chime */
    SFX_POWERUP,          /* a capsule caught: a fast rising sparkle */
    SFX_POWER_DOWN,       /* a power-up weapon ran out: two falling notes */
    SFX_SPECIAL_USE,      /* a special switched on: a rising whoosh with a chime */
    SFX_SMART_BOMB,       /* the smart bomb: a huge deep boom */
    SFX_SHIELD_BREAK,     /* the shield popped: a glassy crack */
    SFX_DENIED,           /* can't use that now: a short low buzz */
    /* M9 stage 3: bonuses */
    SFX_COMBO_UP,         /* the combo multiplier went up: a quick bright blip pair */
    SFX_EXTRA_LIFE,       /* an extra life: a longer triumphant arpeggio */
    SFX_MEDAL,            /* a medal caught: a sparkly ping */
    /* The game's own sounds: glassy and organic rather than metallic. */
    SFX_PRUNER_SHOT,      /* the Pruner's shot: a short glassy "pew" */
    SFX_SEGMENT_POP,      /* a Coil body segment shot: a bright rising pop */
    SFX_HEAD_BURST,       /* a Coil head shot: a thump under a falling chime */
    SFX_COIL_SPLIT,       /* a Coil cut in two: a quick two-note snip */
    SFX_COIL_ENTER,       /* a Coil comes onto the field: a low rising hum */
    SFX_CRYSTAL_CHIP,     /* a shot chips a crystal: a tiny glass "tink" */
    SFX_CRYSTAL_SHATTER,  /* a crystal breaks: falling glass notes in a hiss */
    SFX_CRYSTAL_SPROUT,   /* the Rootline grows a crystal: three soft rising notes */
    SFX_DASH,             /* the slip dash: a quick airy whoosh with a rising glint */
    SFX_LANCE_READY,      /* the lance is charged: three bright notes a fourth apart */
    SFX_LANCE_FIRE,       /* the lance: a bright piercing beam over a falling shimmer */
    SFX_LUMEN_DIM,        /* a Coil dimmed a lumen: two soft glass notes falling */
    SFX_WYRM_ARRIVE,      /* the Lattice Wyrm comes: a deep growl rising under a rumble */
    SFX_WYRM_GLANCE,      /* a shot glances off its armour: a heavy crystal clink */
    SFX_WYRM_CORE,        /* a core breaks: a thump and a bright falling chime */
    SFX_WYRM_PHASE,       /* it moults / goes frenzied: a two-tone rising call */
    SFX_WYRM_DEFEAT,      /* it is beaten: a long deep boom under a rising arpeggio */
    SFX_HARVEST_RUN,      /* the Harvest Run starts: a quick bright run of notes */
    SFX_HARVEST_END,      /* it ends: the same run, falling, softer */
    SFX_MOTH_ARRIVE,      /* a Lantern Moth comes: a soft fluttering shimmer */
    SFX_MOTH_EAT,         /* it eats a crystal: a tiny glassy crunch */
    SFX_MOTH_SHOT,        /* it is shot: a bright pop with a falling sparkle */
    /* The next creatures' sounds, designed and approved ahead of the
     * creatures themselves (DESIGN.md 4): wired to events as each is built. */
    SFX_SOWER_ARRIVE,     /* a Sower drifts in: a soft airy puff with a high glint */
    SFX_SEED_DROP,        /* it drops a seed: a small falling "pip" */
    SFX_SEED_SHOT,        /* a seed shot before it sprouts: a bright snap */
    SFX_WISP_ARRIVE,      /* a Blight Wisp: an eerie wavering whistle over a low hum */
    SFX_BLIGHT_SPREAD,    /* a crystal is infected: a sour, detuned pair of notes */
    SFX_BLIGHT_CLEANSED,  /* a blighted crystal is shot clean: a rising clear chime */
    SFX_WEAVER_ARRIVE,    /* a Weaver lands: a spinning, rising shimmer */
    SFX_THREAD_SPIN,      /* it spins a thread: a fast rising zip */
    SFX_THREAD_CUT,       /* a thread is cut: a high twang that falls away */
    /* M12 (2026-11-28): the sound pass, own voices for the stand-ins (TECH_DEBT TD-011 to TD-014). Defined in sfx_m12.c. */
    SFX_MIRROR_PING,      /* a mirror turns a shot: a bright high ping with a glint */
    SFX_PLATE_KNOCK,      /* a shot knocks on an Armoured plate: a dull crystal knock */
    SFX_FIELD_SHIFT,      /* a new grove changes the crystals: a rising shimmer */
    SFX_FRENZY,           /* a Coil goes frenzied: an angry rising warble */
    SFX_SPECIAL_PRUNE,    /* Prune Wave: a long sweeping whoosh over a falling boom */
    SFX_SPECIAL_MINE,     /* Seed Mine planted: a low thunk and a small chime */
    SFX_SPECIAL_STASIS,   /* Stasis: a glassy sweep falling as time freezes */
    SFX_SPECIAL_BURST,    /* Lumen Burst: a flash of noise over a falling ring */
    SFX_SPECIAL_DRONE,    /* Guardian drone: a rising hum that locks on */
    SFX_ELITE_ARRIVE,     /* an Elite comes: a low brassy two-note horn */
    SFX_ELITE_HIT,        /* an Elite takes a hit: a heavy clank */
    SFX_UPGRADE_OFFER,    /* CHOOSE 1 OF 3 opens: a soft rising chord */
    SFX_MATRIARCH_ARRIVE, /* the Bloom Matriarch: a warm pad swelling open */
    SFX_LANTERN_ARRIVE,   /* the Abyss Lantern: a long sonar ping over a deep drone */
    SFX_TANGLE_ARRIVE,    /* Tanglewood: a creaking, rustling growl */
    SFX_HEART_ARRIVE,     /* the Blight Heart: two slow heartbeats */
    SFX_GUARD_HIT,        /* a guardian's weak point is hurt: a ring and a thump */
    SFX_GUARD_OPEN,       /* a weak point opens: a rising three-note call */
    SFX_GUARD_CLOSE,      /* it closes again: a falling pair and a soft shut */
    SFX_GUARD_VOLLEY,     /* the Matriarch throws seeds: a spitting whoosh */
    SFX_GUARD_WARN,       /* the Lantern is about to pull: a rising sonar */
    SFX_GUARD_PULL,       /* the pull / a vine rooting: a deep rumble */
    SFX_GUARD_VINE,       /* Tanglewood starts a vine: a creak */
    SFX_GUARD_PULSE,      /* the Heart pulses blight: a deep beat */
    SFX_MODIFIER,         /* a grove modifier starts: a two-tone fanfare */
    SFX_VICTORY,          /* THE THICKET IS QUIET: a long rising run */
    SFX_SURGE_ON,         /* a SURGE is taken: a big rising sweep over a chord */
    SFX_SPECIAL_ARC,      /* ARC: a crackle of lightning */
    SFX_SPECIAL_SHIELD,   /* SHIELD raised: a rising bell-like hum */
    SFX_COUNT
} SfxId;

/* Generates sound 'id' as mono float samples (-1..1) at 'sample_rate'.
 *
 * On success, '*out_samples' points to a NEW HEAP BUFFER of '*out_count'
 * floats, and the CALLER OWNS it: it must be released with SDL_free().
 * Returns false (and sets nothing) if memory runs out.
 *
 * 'float **out_samples' is a pointer to the caller's pointer variable. The
 * function needs that extra level so it can make the caller's pointer point
 * at the buffer it allocates. */
bool sfx_generate(SfxId id, int sample_rate, float **out_samples, int *out_count);

/* A short lowercase name for each sound ("player_shot"...), used for file
 * names of the generated sample sets (assets/sfx/<set>/<name>.wav). */
const char *sfx_name(SfxId id);

/* M14: sounds the player must hear even when the mixer is full (the smart
 * bomb, the ship blowing up, an extra life, an achievement): the mixer
 * steals other voices first. */
bool sfx_important(SfxId id);
