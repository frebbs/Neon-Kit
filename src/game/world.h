/* =============================================================================
 * game/world.h: one play session (all the state of a game in progress)
 *
 * The World is plain data plus the rules that change it. It never draws
 * during an update and never touches the window, so the tests can run whole
 * games headless, fast and repeatably (same seed + same inputs = same game).
 *
 * It holds the field of crystals (Grid), the player (Pruner and its shots),
 * the Coils, the wave's schedule of Coils still to come, the score and
 * lives, and this tick's events. world.c has the core rules, the other
 * world_*.c files one job each (shots, Coil types, the guardian, each
 * creature), world_draw*.c the drawing.
 *
 * Ownership: the World holds no pointers it owns. Everything is embedded,
 * so a World can be copied, reset with world_start, or thrown away without
 * any clean-up.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/events.h"
#include "core/rng.h"
#include "input/input.h"
#include "render/renderer.h"
#include "game/art.h"
#include "game/boss.h"
#include "game/coil.h"
#include "game/critters.h"
#include "game/difficulty.h"
#include "game/grid.h"
#include "game/mode.h"
#include "game/moth.h"
#include "game/particle.h"
#include "game/pruner.h"
#include "game/rewards.h"
#include "game/ship.h"
#include "game/waves.h"

typedef enum WorldPhase {
    PHASE_WAVE_INTRO,   /* "WAVE n / GET READY": the Pruner can move, no Coils yet */
    PHASE_PLAYING,
    PHASE_WAVE_CLEAR,   /* every segment gone: a short breath before the next wave */
    PHASE_GAME_OVER,
    PHASE_HARVEST_RUN,  /* after a guardian: 30 s of lumens to shoot, nothing can hurt you */
    PHASE_UPGRADE,      /* after the Harvest Run: the game waits on CHOOSE 1 OF 3 (world_upgrades.c) */
} WorldPhase;

/* Everything needed to start a game. Filled in by the App (or a test). */
typedef struct GameSetup {
    GameMode   mode;
    Difficulty difficulty;
    Uint64     seed;            /* the same seed always plays the same game */
    bool       infinite_lives;  /* dev cheat (F9): the run is marked cheated */
    bool       demo;            /* attract mode (M13): nothing counts */
    int        speed_percent;   /* the game speed setting (100 / 85 / 70); 0 = 100 */
    ShipType   ship;            /* the craft flown (game/ship.h); 0 = the balanced one */
    bool       cheat_ship;      /* that craft is only open thanks to the dev cheat: the run is marked cheated */
} GameSetup;

/* A Coil that enters later in the wave. */
typedef struct WaveSpawn {
    float delay;     /* seconds into the wave */
    int   length;    /* segments */
    int   side;      /* +1 enters from the left, -1 from the right */
    bool  wyrm;      /* the Lattice Wyrm instead of a Coil (Glasswood's guardian wave) */
    Uint8 type;      /* a CoilType: plain, Armoured, Phase or Root (from the wave's WaveDef) */
} WaveSpawn;

typedef struct World {
    GameSetup  setup;           /* how this game was started ("play again" reuses it) */
    GameMode   mode;
    Difficulty difficulty;
    ShipType   ship;            /* the craft flown: its numbers go into the Pruner's stats every tick (world_rewards.c) */
    Uint64     seed;
    Rng        rng;             /* the rules' randomness (seeded from 'seed') */

    WorldPhase phase;
    float      phase_time;      /* seconds in the current phase */
    float      time;            /* seconds since the game started (for animation) */

    int        wave;
    int        score;
    int        lives;
    int        hi_score;        /* the table's best, shown in the HUD (set by the App) */
    int        next_extra_life; /* the score that earns the next life */
    bool       wave_life_lost;  /* a life was lost this wave (the "flawless" flag) */
    int        wave_misses;     /* shots that hit nothing this wave (the "perfect" flag) */
    int        harvest;         /* lumen crystals harvested when the last wave was cleared (for the HUD) */
    int        combo;           /* the multiplier for segment points: 1, or more after quick cuts */
    float      combo_time;      /* seconds left to shoot another segment before it drops back to 1 */
    int        lance_charge;    /* crystals broken towards the next lance (full at world_lance_need) */
    float      lance_flash;     /* seconds the last lance's beam is still drawn (drawing only) */
    float      lance_x, lance_y;/* where it was fired from */
    float      root_alarm;      /* 0..1: eases towards 1 while a Coil is in the root zone (drawing only) */
    bool       guardian;        /* this is a guardian wave (until the guardian is beaten): world_bosses.c */
    Boss       boss;            /* which guardian, and the four that aren't Coils (game/boss.h); the Wyrm's own numbers are below */
    int        wyrm_cores_total, wyrm_cores_alive;   /* its weak points: the health bar */
    int        wyrm_phase;      /* 0 walks, 1 moults, 2 frenzied (by the cores left) */
    int        run_lumens;      /* lumens shot in this Harvest Run */
    Grid       run_saved;       /* the field as it was before the Harvest Run (it comes back after) */
    MothSwarm  moths;           /* the Lantern Moths (world_creatures.c) */
    float      moth_timer;      /* seconds until the next moth may come */
    CritterSet critters;        /* Sowers and their seeds, Wisps, Weavers and their threads (game/critters.h) */
    float      sower_timer, wisp_timer, weaver_timer;   /* seconds until the next of each may come */
    float      blight_timer;    /* seconds until the blight spreads again (world_blight.c) */
    int        cheat_creature;  /* the dev cheat's next arrival (moth, Sower, Wisp, Weaver, each Coil type, then an Elite of each creature, round) */
    Rewards    rewards;         /* capsules, the capsule weapon, the special slots, upgrades (game/rewards.h) */
    int        palette;         /* this wave's palette (palette_get) */
    int        palette_from;    /* the wave before's: the colours crossfade from it in the intro (drawing only) */
    int        grove;           /* which grove this wave is in (game/grove.h): its palettes and look */
    int        grove_from;      /* the last wave's grove: a new grove's backdrop fades in over it (drawing only) */
    WaveDef    def;             /* this wave as planned (game/waves.h): its Coils, speed, creature rates, guardian (world_waves.c) */
    int        modifier;        /* this grove's GroveModifier (Endless and Daily; MOD_NONE in Classic) */
    bool       modifier_forced; /* the dev cheat chose it: it stays until the game ends */
    int        loop;            /* Classic: times the hand-made list has been played through (0 = the first time) */
    float      dark;            /* 0..1: how dark a DARK GROVE is now (it eases; drawing only) */
    float      quiet_time;      /* seconds the "THE THICKET IS QUIET" card still shows (Classic's last guardian beaten) */
    int        quiet_bonus;     /* the points that paid, for the card */

    bool       cheated;              /* a dev cheat was used: nothing counts */
    bool       cheat_infinite_lives;
    bool       cheat_immortal;       /* nothing can kill the Pruner (dev cheat, F9) */
    bool       demo;
    int        speed_percent;        /* < 100: a slowed game, no hi-score (accessibility) */
    float      shake_strength;       /* 0..1 from the settings (accessibility) */
    float      trauma;               /* 0..1 screen shake, decaying */
    int        hitstop;              /* ticks the game holds still for (a head just went) */

    Grid       grid;
    Pruner     pruner;
    CoilField  coils;
    WaveSpawn  spawns[WAVE_SPAWN_MAX];   /* this wave's Coils, in order of arrival */
    int        spawn_count, spawn_next;
    float      wave_time;                /* seconds of PLAYING this wave */

    ParticleSystem particles;   /* effects only: never read by the rules */
    EventQueue     events;      /* this tick's events; the App dispatches them */
} World;

/* Starts a fresh game: a new field, wave 1's intro. Emits EVT_GAME_STARTED
 * and EVT_WAVE_STARTED. */
void world_start(World *w, const GameSetup *setup);

/* One fixed tick (dt is always GAME_TICK_DT). The events queue is cleared
 * at the start of every update, so it holds only this tick's events. */
void world_update(World *w, const Input *in, float dt);

/* The streamed images (game/art.h) this World needs now or soon, most
 * urgent first, written into want[0..max-1]; returns how many: the grove's
 * layers, the last grove's backdrop while the new one fades in, and the
 * next grove's layers during a guardian wave and the Harvest Run. */
int world_art_wanted(const World *w, ArtId *want, int max);

/* Draws the field and the HUD (world_draw.c). 'alpha' (0..1) interpolates
 * between the last two ticks. 'art' may be NULL (vector shapes only). */
void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha);

/* True if this run may enter the high-score tables: no cheat, full speed,
 * not the demo. */
bool world_hiscore_counts(const World *w);

/* The accessibility game speed (100 / 85 / 70 %): below 100 marks the run. */
void world_set_speed(World *w, int percent);

/* How intense the adaptive music should be, 0 (calm) .. 1 (full). */
float world_music_intensity(const World *w);

/* Auto-fire (accessibility): holds FIRE in the given input copy. */
void world_apply_autofire(const World *w, Input *in);

/* Dev cheats (Debug builds bind keys to them; the tests call them directly). */
void world_cheat_set_infinite_lives(World *w, bool on);
void world_cheat_skip_wave(World *w);
/* More dev cheats (Debug builds, states/play.c). Each marks the run cheated:
 * it never enters the tables or counts for achievements. */
void world_cheat_set_immortal(World *w, bool on);   /* nothing can kill the Pruner */
void world_cheat_to_guardian(World *w);             /* skip to the next guardian wave */
void world_cheat_clear_wave(World *w);              /* every Coil (or the Wyrm) gone: the wave ends */
void world_cheat_charge_lance(World *w);            /* the lance, ready */
void world_cheat_spawn_moth(World *w);              /* a Lantern Moth, now */
void world_cheat_spawn_creature(World *w);          /* the next in turn, now: moth, Sower, Wisp, Weaver, an Armoured, a Phase and a Root Coil, then an Elite of each creature */
void world_cheat_capsule(World *w);                 /* the next gift in turn: a capsule of each weapon falls by the Pruner, then each special goes into the rack */
void world_cheat_next_modifier(World *w);           /* the next grove modifier in turn (none, DARK GROVE, OVERGROWTH, SWARM, BRITTLE, FRENZY), in any mode, until the game ends; SWARM shows from the next wave */

/* Numbers that upgrades, the craft and the capsule weapon change (so the
 * rules, the HUD and the demo bot all ask here instead of reading 'tune'). */
int   world_lance_need(const World *w);        /* crystals that charge the lance now */
float world_lance_half_width(const World *w);  /* half the beam's width now */
float world_combo_window(const World *w);      /* seconds between cuts that keep the combo */
int   world_lumen_score(const World *w);       /* points for one lumen at the harvest */
int   world_run_lumen_score(const World *w);   /* ...and for one shot in a Harvest Run */

/* The guardian of this wave, for the HUD and the demo bot (world_bosses.c).
 * Name and hint: of the guardian this wave has or would have. Health: 0..1
 * of what it started with (the Wyrm: its cores), below 0 when there is no
 * guardian now; '*phase' (may be NULL) gets its phase, 0..2. */
const char *world_guardian_name(const World *w);
const char *world_guardian_hint(const World *w);
float world_guardian_health(const World *w, int *phase);
/* Where to stand to hit it: true and '*x' set if there is something worth
 * aiming at right now (its weak point while open, a vine's root, blight to
 * cleanse). The demo bot asks; false for the Wyrm (a Coil like any other). */
bool  world_guardian_aim(const World *w, float *x);

/* Where waves come from (world_waves.c). All three are PURE functions of
 * their arguments (and the tuning and the Classic list): the same mode,
 * seed and wave number always give the same answer, whatever happens in play.
 * world_wave_def: wave 'wave' of that game, nothing left open (every Coil
 * has its side, type and time), the grove's modifier applied.
 * world_wave_modifier: the modifier of that wave's grove (MOD_NONE in Classic).
 * world_wave_loop: Classic only: how many times the list is behind us. */
void          world_wave_def(WaveDef *out, GameMode mode, Uint64 seed, int wave);
GroveModifier world_wave_modifier(GameMode mode, Uint64 seed, int wave);
int           world_wave_loop(GameMode mode, int wave);
/* True on the first wave of a grove (its name, hint and modifier are on that wave's card). */
bool          world_grove_first_wave(const World *w);

/* The GENERATOR's curve: how many Coils wave 'wave' brings and how long the
 * first one is (the others are half as long). Endless and Daily use it;
 * Classic's hand-made list follows it loosely. */
int world_wave_coils(int wave);
int world_wave_coil_length(int wave);
