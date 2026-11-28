/* =============================================================================
 * game/world_internal.h: the World's helpers shared by its own files only
 *
 * The rules of a session are split by job: world.c (the tick, waves, the
 * Pruner), world_shots.c, world_coils.c, world_guardian.c (the Lattice Wyrm
 * and the Harvest Run), world_bosses.c and a world_boss_<name>.c for each of
 * the other four guardians, one file per creature, world_rewards.c /
 * world_specials.c / world_upgrades.c (M8's rewards) and world_cheats.c.
 * They share these helpers. Only world*.c include this file: everything else
 * uses world.h. (CLAUDE.md: a module split over several files shares its
 * private helpers through a <module>_internal.h.)
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* Adds an event to this tick's queue, with the World's snapshot. */
void world_emit(World *w, EventType type, int value, float x);
void world_set_phase(World *w, WorldPhase phase);
void world_add_trauma(World *w, float amount);       /* screen shake */
void world_combo_hit(World *w, float x);             /* a segment was destroyed: the combo goes on */
void world_add_score(World *w, int points, float x); /* times the difficulty; extra lives */
void world_crystal_broken(World *w, float x);        /* the event, and a step towards the lance */
void world_grow_crystal_at(World *w, int col, int row);              /* if allowed there */
void world_destroy_segment(World *w, int seg, bool leave_crystal);   /* effects, events, score */
void world_bloom_burst(World *w, int col, int row);
void world_start_wave(World *w, int wave);
void world_clear_spawn_area(World *w);                /* no crystals round the Pruner */
void world_update_player(World *w, const Input *in, float dt);   /* move, fire, the lance, shots */

/* Effect colours both world.c and world_shots.c use (defined once, in
 * world.c: 'extern' here only says they exist). */
extern const Color WORLD_CRYSTAL_SPARK, WORLD_BLOOM_SPARK;

/* world_shots.c: the Pruner's shots in flight ------------------------------ */

/* Moves the shots and finds what each one hits along its path: a creature,
 * a Coil segment, a crystal (chipped), blight (cleansed) or a MIRROR, which
 * turns the shot diagonally instead of stopping it. */
void world_update_shots(World *w, float dt);

/* world_coils.c: the Coil types (Armoured, Phase, Root) -------------------- */

CoilType coils_roll_type(World *w);                     /* which type a Coil of this wave is (by grove), from the World's randomness */
CoilType coils_type_for(Rng *rng, int grove);           /* the same roll from any generator (the wave generator has its own) */
bool coils_spawn(World *w, int length, int side, CoilType type);   /* a Coil enters at the entry row, now */
bool coils_plate_shot(World *w, int seg);               /* true: an Armoured head's plate took the shot */
void coils_after_cut(World *w, const CoilHit *hit);     /* a cut Armoured Coil: its new head grows a plate */
void coils_update(World *w);                            /* once a tick: Root Coils blight what they pass through */

/* world_rewards.c: capsules, the capsule weapons, Elites ------------------- */

/* Writes the Pruner's numbers for this tick: the tuning file's, changed by
 * the craft, the upgrades taken and the capsule weapon that is on. */
void rewards_apply_stats(World *w);
/* Once a tick while the Pruner is in play: capsules fall, lie and are
 * picked up, the weapon runs down, USE fires a special, and the specials
 * that are out do their work (specials_update). */
void rewards_update(World *w, const Input *in, float dt);
/* A capsule of 'kind' appears at 'at' and starts sinking. False: the pool is full. */
bool rewards_drop_capsule(World *w, Vec2 at, CapsuleKind kind);
/* Which capsule a drop is: a special, or one of the three weapons (rolled). */
CapsuleKind rewards_roll_capsule(World *w, bool elite);   /* a surge (rare), a special or one of the weapons */
void rewards_head_killed(World *w, Vec2 pos);            /* a Coil head was destroyed: maybe a capsule (with the pity clock) */
void rewards_wave_cleared(World *w);                     /* a wave was cleared: a flawless one pays a capsule */
/* world_surges.c: SURGES, the SHIELD and CHAIN REACTION */
void  surge_start(World *w, SurgeType type);
void  surges_update(World *w, float dt);
void  surge_chain_blast(World *w, Vec2 at);              /* CHAIN REACTION: blows up the Coils round 'at' (nothing unless that surge is on) */
bool  shield_absorb(World *w);                           /* a SHIELD takes this hit: true = the Pruner lives */
void  shield_raise(World *w);                            /* the SHIELD special */
void  world_fire_lance(World *w);                        /* the lance, from the Pruner (also LANCE STORM's) */
/* The Pruner takes a capsule: a weapon applies (or levels up); a special
 * capsule's 'special' goes into a free slot (or scores if all are full). */
void rewards_take(World *w, CapsuleKind kind, SpecialType special);
/* A creature of 'kind' was destroyed at 'pos': an Elite always drops a
 * capsule, the others by tune.capsule_chance. */
void rewards_creature_killed(World *w, CreatureKind kind, Vec2 pos, bool elite);
void rewards_player_died(World *w);                   /* the capsule weapon loses tune.weapon_death_levels */
/* A creature has just arrived: from tune.elite_first_wave it may be an
 * Elite (tune.elite_chance); then *elite and *hp are set. 'x': where (for the sound). */
void rewards_maybe_elite(World *w, bool *elite, Uint8 *hp, float x);
/* A hit reached a creature with '*hp' hits left: true if it SURVIVES it (an
 * Elite with hits to spare: one is taken off). False: destroy it. */
bool rewards_elite_absorbs(World *w, Uint8 *hp, Vec2 pos);
int  rewards_creature_points(int base, bool elite);   /* an Elite is worth tune.elite_score times as much */
float rewards_capsule_ground_time(const World *w);    /* seconds a capsule lies before it fades */
float world_pruner_hit_scale(const World *w);         /* x the radii at which things destroy the Pruner (the craft's size) */

/* world_specials.c: the five specials -------------------------------------- */

bool specials_gain(World *w, SpecialType type);       /* into the first free slot; false: all three are full */
void specials_use(World *w);                          /* fires slot 1 (if any); the others move up */
void specials_update(World *w, float dt);             /* mines wait for a head, the drone orbits and hits, stasis and the flashes run down */

/* world_upgrades.c: choose 1 of 3 after a guardian ------------------------- */

void  upgrades_after_guardian(World *w);              /* the Harvest Run is over: PHASE_UPGRADE (or straight on, if nothing is left to offer) */
void  upgrades_update(World *w, const Input *in, float dt);   /* left / right moves, FIRE takes; then the next wave */
void  upgrades_take(World *w, UpgradeType type);      /* one more level of it (an extra life is given at once) */
float upgrades_bonus(const World *w, UpgradeType type);       /* levels taken x tune.upgrade_step: what the rules add or multiply by */

void world_kill_pruner(World *w);                     /* a life lost */
bool world_pruner_hittable(const World *w);           /* can something kill it now (not invulnerable, not the immortal cheat) */

/* world_creatures.c ------------------------------------------------------ */

void creatures_wave_start(World *w);                   /* no moths, the first one due soon */
void creatures_update(World *w, float dt);             /* spawn, fly, eat, touch */
bool creatures_shot(World *w, Vec2 p);                 /* true if a shot at p hit a moth */
void creatures_lance(World *w, float x, float half, float below_y);   /* the lance's column */
void creatures_harvest_run(World *w);                  /* harmless moths for the run */
void creatures_scatter(World *w);                      /* the wave is over: off they go */
void creatures_spawn_moth(World *w);                   /* a moth now (the dev cheat) */

/* A creature comes every gap_min..gap_max seconds of play from 'first_wave'
 * on (never in a guardian wave), while fewer than 'max_alive' are out.
 * True when one is due now (and the timer is reset). Shared by every kind.
 * The wave's plan can overrule the first wave and the pace for 'kind'
 * (WaveDef.creatures: 0 = never this wave, 2 = twice as often). */
bool creatures_due(World *w, CreatureKind kind, float *timer, float dt, int first_wave, float gap_min, float gap_max, int alive, int max_alive);

/* world_sower.c: the Sower and its seeds ----------------------------------- */
bool sower_spawn_now(World *w);                         /* a Sower now (false: none could come) */
void sowers_update(World *w, float dt);                 /* spawn, drift, drop seeds, seeds sprout */
bool sowers_shot(World *w, Vec2 p);                     /* a shot at p hit a Sower or a seed */
void sowers_lance(World *w, float x, float half, float below_y);

/* world_blight.c: the Blight Wisp, blight and frenzy ----------------------- */
bool wisp_spawn_now(World *w);
void blight_update(World *w, float dt);                 /* Wisps fly and infect, blight spreads, Coils frenzy */
bool wisps_shot(World *w, Vec2 p);
void wisps_lance(World *w, float x, float half, float below_y);
bool blight_shot(World *w, int col, int row);           /* a shot reached blighted crystal (col, row): it is cleansed */
bool blight_infect(World *w, int col, int row);         /* blights the crystal there if it can be (plain or lumen, under blight_max) */
/* The Blight Heart's pulse: blight at (col, row) whatever blight_max says,
 * in the crystal there or in a new plain one grown for it. False: it can't
 * be (a bloom, mirror or thorn, a thread, barren ground, already blighted). */
bool blight_seed(World *w, int col, int row);

/* world_weaver.c: the Weaver and its threads ------------------------------- */
bool weaver_spawn_now(World *w);
void weavers_update(World *w, float dt);                /* spawn, fly, spin, threads checked for cut anchors */
bool weavers_shot(World *w, Vec2 p);                    /* a shot at p hit a Weaver, or was stopped by a thread */
void weavers_lance(World *w, float x, float half, float below_y);

/* world_waves.c: where waves come from, and the grove modifiers (M10) ------- */

/* The generator: wave 'wave' of the run 'seed' on the game's wave curve;
 * 'vary': with Endless's small changes of length and speed. Sides and types
 * are rolled; times are left to world_wave_def. */
void world_wave_generate(WaveDef *out, Uint64 seed, int wave, bool vary);
void world_wave_prepare(World *w);          /* a wave is starting: its modifier, its loop and its WaveDef (w->def) */
void world_plan_wave(World *w);             /* w->def into the wave's schedule and the Coils' speed (or the guardian) */
void world_modifier_announce(World *w);     /* EVT_MODIFIER_STARTED, if the grove has one */
void modifiers_update(World *w, float dt);  /* once a tick: the dark eases, BRITTLE wears crystals down, the victory card's clock */
float modifiers_regrow_rate(const World *w);   /* x how fast crystals heal (OVERGROWTH) */
int   modifiers_sprouts(const World *w);       /* crystals a Rootline turn sprouts (OVERGROWTH) */
void world_thicket_quiet(World *w);         /* a guardian is beaten: if it was Classic's last, the bonus and the card */

/* world_grove.c ---------------------------------------------------------- */

/* Draws the grove behind the field: backdrop, giant trees, tendrils (drawing only). */
void world_draw_grove(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha);

/* world_grove_life.c: life out in the forest and its reactions (drawing only; 'shift' is the parallax). */
void world_draw_life_far(const World *w, Renderer *r, const Art *art, float t, float shift);
void world_draw_life_near(const World *w, Renderer *r, const Art *art, float t, float shift);

/* world_draw_critters.c -------------------------------------------------- */

void world_draw_critters_under(const World *w, Renderer *r);   /* threads (under the crystals) */
void world_draw_critters(const World *w, Renderer *r, const Art *art, float alpha);   /* seeds, Sowers, Wisps, Weavers */
/* A blighted crystal at c, 's' across, at brightness 'lit'; 'cell' sets its own clock. */
void world_draw_blight(Renderer *r, const Art *art, Vec2 c, float s, float lit, float time, int cell);

/* world_draw.c's small drawing helpers, shared with the other world_draw_*.c files. */
void world_draw_ngon(Renderer *r, Vec2 c, float radius, int n, float turn, float width, Color color);   /* a regular polygon outline */
void world_draw_sprite_fit(Renderer *r, const Texture *tex, Vec2 p, float size, float turn, Color tint); /* longer side fitted to 'size' */
void world_draw_head_glow(Renderer *r, const CoilField *f, int index, Vec2 p, float s);                  /* a head's halo and leading spark */

/* world_draw_rewards.c: capsules, specials, Elites, the choice screen ------- */

/* In the field (they shake with it): capsules, Seed Mines, the drone, the
 * Coils' frost while STASIS holds, the flashes of the burst and the Prune Wave. */
void world_draw_rewards(const World *w, Renderer *r, const Art *art, float alpha);
/* Over the HUD: the weapon and its timer, the three special slots, and in
 * PHASE_UPGRADE the three cards to choose from. */
void world_draw_rewards_hud(const World *w, Renderer *r, const Art *art);
/* The mark of an Elite round a creature drawn 'size' across: a turning
 * double ring with one pip per hit it still takes. */
void world_draw_elite_ring(Renderer *r, Vec2 p, float size, float time, int hp);

/* world_draw_types.c: the looks of M6 / M7's new things -------------------- */

/* The vector shape of a mirror or thorn crystal (no sprite, or GRAPHICS = VECTORS). */
void world_draw_special_crystal(Renderer *r, CellKind kind, Vec2 c, float s, float lit, bool flash);
/* A mirror's moving glint, drawn over its sprite or its vector shape. */
void world_draw_mirror_glint(Renderer *r, Vec2 c, float s, float lit, float time, int cell);
/* The faint scar on a barren square (where a thorn broke). */
void world_draw_barren(const World *w, Renderer *r, float dim);
/* One segment of an Armoured, Phase or Root Coil (plain Coils and the Wyrm are world_draw.c's). */
void world_draw_typed_segment(const World *w, Renderer *r, const Art *art, const Coil *c, int index, Vec2 p, float pulse);
/* The colour an entry warning takes for a Coil of 'type' (so the type reads before it arrives). */
Color world_coil_type_color(int type);

/* world_guardian.c ------------------------------------------------------- */

/* True if 'wave' is a guardian wave (every tune.wyrm_every-th). */
bool guardian_wave(int wave);

/* Spawns the Lattice Wyrm (instead of a Coil from the wave's schedule). */
void guardian_spawn(World *w, int side);

/* A shot reached segment 'seg' of the Wyrm: armour, plate or core.
 * Returns true: a shot at the Wyrm is always spent. */
bool guardian_shot(World *w, int seg);

/* Once a tick while PLAYING a guardian wave: new heads get their armour,
 * pieces with no core left crumble, the phase (and speed) follows the cores
 * left. */
void guardian_update(World *w);

/* The guardian is beaten (every Wyrm segment gone, or a Boss's health): the
 * bonus, and the Harvest Run begins. */
void guardian_defeated(World *w);

/* world_bosses.c: the five guardians as one ------------------------------- */

/* A guardian's functions (see the top of world_bosses.c for what a function
 * pointer is). 'void (*update)(World *w, float dt)' reads: "update is a
 * POINTER to a function that takes (World *, float) and returns nothing".
 * blast and cleansed may be NULL: not every guardian needs them. */
typedef struct BossOps {
    const char *name;       /* over its health bar */
    const char *hint;       /* on its intro card: how to hurt it */
    CoilType    coil_type;  /* the Coils it calls */
    void (*begin)(World *w);                           /* the guardian wave is planned: place it */
    void (*update)(World *w, float dt);                /* one tick of the fight */
    bool (*shot)(World *w, Vec2 p);                    /* a shot is at p: true if it stops here */
    void (*lance)(World *w, float x, float half);      /* the lance's beam: column x, 'half' wide each side */
    void (*blast)(World *w, Vec2 centre, float radius);   /* a Lumen Burst: its seeds, vines... in reach */
    void (*cleansed)(World *w, int col, int row);      /* a blighted crystal there was cleansed */
    bool (*aim)(const World *w, float *x);             /* where the demo bot should stand, if anywhere */
} BossOps;

/* Each boss file defines its own (extern: "it exists, in another .c file"). */
extern const BossOps BOSS_MATRIARCH_OPS, BOSS_LANTERN_OPS, BOSS_TANGLEWOOD_OPS, BOSS_HEART_OPS;

GuardianKind guardian_kind_for_wave(int wave);          /* the guardian of that wave's grove */
/* A guardian wave is being planned: the Wyrm goes into the wave's schedule
 * (entering from 'side'), any other guardian is placed at once. */
void guardians_plan(World *w, int side);
bool guardians_alive(const World *w);                   /* a Boss still to beat (the Wyrm is counted by its segments) */
/* Once a tick while PLAYING a guardian wave. 'frozen': STASIS holds. */
void guardians_update(World *w, float dt, bool frozen);
bool bosses_shot(World *w, Vec2 p);                     /* a shot (or the drone) at p: true if a Boss took or stopped it */
void bosses_lance(World *w, float x, float half);       /* the lance's beam */
void bosses_blast(World *w, Vec2 centre, float radius); /* a Lumen Burst */
void bosses_cleansed(World *w, int col, int row);       /* a blighted crystal was cleansed (the Blight Heart counts them) */

/* Shared by the world_boss_*.c files. */
void boss_damage(World *w, int hits, Vec2 at);          /* health off, the flash, points, phases; at 0 it is beaten */
void boss_glance(World *w, Vec2 at);                    /* a shot that did nothing: sparks and the sound */
void boss_set_open(World *w, bool open, float seconds); /* the weak point opens or closes, for 'seconds' */
bool boss_point_in(Vec2 p, Vec2 centre, float radius);
bool boss_heart_in_ring(const World *w, int col, int row);    /* (col, row) is in the ring the Blight Heart wants healed now (drawing) */

/* world_draw_bosses.c ---------------------------------------------------- */

void world_draw_bosses(const World *w, Renderer *r, const Art *art, float alpha);       /* the guardian, its seeds, vines and rings */
/* The darkness over the field (the Abyss Lantern's, or a DARK GROVE's),
 * with a hole of light round everything that glows, and then the Lantern's
 * lure on top of it. */
void world_draw_boss_dark(const World *w, Renderer *r, const Art *art, float alpha);

/* One tick of the Harvest Run; at its end, the next wave. */
void harvest_run_update(World *w, const Input *in, float dt);

/* A crystal broken during the Harvest Run: lumens score the run's points. */
void harvest_run_crystal(World *w, CellKind kind, float x);
