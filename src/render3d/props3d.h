/* =============================================================================
 * render3d/props3d.h: ready-made things for a 3D world, drawn into the lit pass
 *
 * WHAT. The common things of a 3D game's levels, each a VECTOR SHAPE built
 * from posed solids (render3d/shape3d.h) into a Depth3 pass (render3d/
 * depth3d.h): trees (broadleaf, pine, palm, dead), bushes, grass, mushrooms,
 * rocks, crates, barrels, wall panels, pillars, arches, door slabs, keycards,
 * pickup boxes (health, ammo), lamp posts, and two posed RIGS that walk,
 * attack, flinch and fall: a humanoid and a quadruped.
 *
 * THE LOOK IS THE GAME'S. Each builder reads a small PARAMS struct (sizes,
 * shares, Paint colours and glows). A *_default function fills the engine's
 * values (a plain, readable look); a game changes what it wants, so two
 * games drawing the same tree look like two games.
 *
 * DETERMINISTIC. Everything a thing's shape varies by (a tree's lean, its
 * branches, a rock's facets) comes from its SEED through props3_hash01: the
 * same seed always draws the same thing, so nothing is stored and nothing is
 * random at draw time. What moves (the wind, a bob, a pose) comes from the
 * caller's clock in the Props3View, or from the arguments.
 *
 * DRAWING ONLY. Nothing here changes a game's state; the rules side of the
 * same things is in systems/ (doors3d.h, pickups3d.h, hazards3d.h,
 * walker3d.h). A thing that should block bodies is a solid of the game's
 * (a brush, a box): props3_tree_trunk_radius says how wide a trunk is drawn.
 *
 * COST. A near tree is about 150 to 350 triangles, a low one (Props3View.low)
 * about a third; a rig is about 40 boxes. Faces go through depth3_polygon:
 * no allocation, a few corners on the stack. They work in a collecting
 * Depth3 (depth3_begin_collect), so a game's drawing can be counted headless.
 *
 * Axes as render3d/math3d.h: x east, y up, z north; yaw 0 faces north. The
 * things placed by a FRAME (crates, barrels, walls, doors, pickups, rigs)
 * stand on the frame's origin with its y up and face its z; the plants and
 * rocks stand at a base point, upright.
 *
 * Generalised from Neon FPV's props (its flora, doors, keycards, pickups and
 * monster rigs); recipe in docs/guide/3d-world-kit.md.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "render3d/depth3d.h"
#include "render3d/shape3d.h"

/* ---- Common ------------------------------------------------------------------ */

/* A repeatable number 0..1 from a seed and a counter 'k' (an integer hash:
 * a small change to either changes every bit). The same as Neon FPV's
 * flora_hash01, so its scattered props keep their shapes. */
float props3_hash01(Uint32 seed, Uint32 k);

/* How the props are drawn this frame: the wind, the detail, the clock. */
typedef struct Props3View {
    float time;              /* seconds: the wind's clock (and anything that pulses) */
    Vec3  wind;              /* flat: the way the wind pushes; its length is how far a top sways, metres per
                              * metre of height, at a full gust (0: still air) */
    float flutter;           /* metres a leaf bobs per metre out from its stem (0: none) */
    bool  low;               /* fewer faces: a far thing */
    int   detail;            /* the depth3 detail picture (1..) bark, caps and stones wear; 0: none */
    float detail_strength;   /* its strength (depth3_set_detail) */
} Props3View;

/* Time 0, a light wind from the south-west, a little flutter, full faces, no detail picture. */
Props3View props3_view_default(void);

/* A Paint 'c' with glow 'g' (a short way to write one). */
Paint props3_paint(Color c, float glow);

/* 'c' as a thing hurt 'flash' ago shows it (1 just hit .. 0 none): white-hot
 * for a moment, then fading through red; 'glow' is its own glow. */
Paint props3_hurt_paint(float flash, Color c, float glow);

/* ---- Plants and rocks (upright at 'base', shaped by 'seed') ------------------ */

typedef enum Props3TreeKind {
    PROPS3_TREE_BROADLEAF,   /* a trunk splitting into a few boughs under round clumps of leaves */
    PROPS3_TREE_PINE,        /* a straight trunk under stacked tiers of needles, narrowing to a point */
    PROPS3_TREE_PALM,        /* a tall curving trunk under a crown of drooping fronds */
    PROPS3_TREE_DEAD,        /* bare: a trunk and branches splitting into twigs */
    PROPS3_TREE_KINDS
} Props3TreeKind;

typedef struct Props3Tree {
    Props3TreeKind kind;
    float height;            /* metres, foot to top */
    float trunk_share;       /* the trunk's radius at its foot, as a share of the height */
    float lean;              /* radians: the most a seed leans it */
    float crown_share;       /* the crown's radius as a share of the height (broadleaf, pine) */
    int   crown;             /* clumps, tiers, fronds or branches (0: the kind's own) */
    Paint bark;
    Paint leaf;              /* the crown near the trunk ... */
    Paint leaf_tip;          /* ... and towards its tips (a glow here makes them glow) */
} Props3Tree;

Props3Tree props3_tree_default(Props3TreeKind kind);
void props3_tree(Depth3 *d, const Props3View *v, Vec3 base, const Props3Tree *t, Uint32 seed);
/* The trunk's radius at its foot, metres: for the game's solid round it. */
float props3_tree_trunk_radius(const Props3Tree *t);

typedef struct Props3Bush {
    float size;              /* metres across, about as tall */
    int   clumps;            /* round clumps of leaves (0: from the seed, 4..7) */
    Paint leaf, leaf_tip;
    Paint berry;             /* small fruit or flowers on some clumps (glow 0 and black: none) */
    float berry_share;       /* the share of clumps with them */
} Props3Bush;

Props3Bush props3_bush_default(void);
void props3_bush(Depth3 *d, const Props3View *v, Vec3 base, const Props3Bush *b, Uint32 seed);

typedef struct Props3Grass {
    float height;            /* metres, the tallest blade */
    int   blades;            /* (0: 10, or 5 when low) */
    float width;             /* a blade's half width at its foot, metres */
    Paint blade, tip;
} Props3Grass;

Props3Grass props3_grass_default(void);
void props3_grass(Depth3 *d, const Props3View *v, Vec3 base, const Props3Grass *g, Uint32 seed);

typedef struct Props3Mushroom {
    float height;            /* metres to the top of its cap */
    float cap_share;         /* the cap's radius as a share of the height */
    int   count;             /* mushrooms in the cluster (1: one; 0: from the seed, 1..4) */
    Paint stalk, cap, gills; /* give the gills a glow for a glowing fungus */
    Paint spots;             /* spots on the cap (glow 0 and black: none) */
} Props3Mushroom;

Props3Mushroom props3_mushroom_default(void);
void props3_mushroom(Depth3 *d, const Props3View *v, Vec3 base, const Props3Mushroom *m, Uint32 seed);

typedef struct Props3Rock {
    float size;              /* metres across */
    float height_share;      /* its height as a share of the size */
    float roughness;         /* 0 smooth .. 1 jagged: how much the seed moves its facets */
    int   pebbles;           /* stones round its foot */
    Paint rock, pebble;
    Depth3Pattern pattern;   /* DEPTH3_PATTERN_ROCK: the shader's noisy stone */
} Props3Rock;

Props3Rock props3_rock_default(void);
void props3_rock(Depth3 *d, const Props3View *v, Vec3 base, const Props3Rock *r, Uint32 seed);

/* ---- Built things (placed by a frame: standing on its origin, facing its z) - */

typedef struct Props3Crate {
    Vec3  half;              /* half its size along the frame's x, y, z */
    float frame_width;       /* the edge boards' width, metres */
    bool  brace;             /* a diagonal board across each side */
    Paint body, frame;
} Props3Crate;

Props3Crate props3_crate_default(void);
void props3_crate(Depth3 *d, const Frame3 *f, const Props3Crate *c);

typedef struct Props3Barrel {
    float radius, height;
    int   sides;             /* 6..12 */
    bool  hazard;            /* a band of hazard stripes (the shader's DEPTH3_PATTERN_STRIPES) and a glowing cap */
    float hurt;              /* 0..1: a hit's flash (props3_hurt_paint) */
    Paint body, rim, band, cap;
} Props3Barrel;

Props3Barrel props3_barrel_default(bool hazard);
void props3_barrel(Depth3 *d, const Frame3 *f, const Props3Barrel *b);

typedef struct Props3Panel {
    Vec3  half;              /* across (x), up (y: half the height), thickness (z) */
    float inset;             /* the panel's frame width, metres */
    int   rows;              /* panels up the wall (seams between them) */
    bool  light;             /* a glowing strip along it */
    float light_height;      /* the strip's height, as a share of the wall's */
    Paint body, frame, seam, strip;
    Depth3Pattern pattern;   /* the face's shader pattern (DEPTH3_PATTERN_PANELS ...) */
} Props3Panel;

Props3Panel props3_panel_default(void);
void props3_wall_panel(Depth3 *d, const Frame3 *f, const Props3Panel *p);

typedef struct Props3Pillar {
    float radius, height;
    int   sides;
    float base_height, cap_height;   /* the plinth and the capital, metres (wider by a share of the radius) */
    float flare;                     /* how much wider they are, a share of the radius */
    Paint body, trim;
    Paint ring;                      /* a glowing ring round the shaft (glow 0 and black: none) */
} Props3Pillar;

Props3Pillar props3_pillar_default(void);
void props3_pillar(Depth3 *d, const Frame3 *f, const Props3Pillar *p);

typedef struct Props3Arch {
    float width;             /* the opening, metres between the posts */
    float height;            /* to the top of the posts (the arch springs from there) */
    float post;              /* a post's half width */
    float depth;             /* half its thickness along z */
    int   segments;          /* blocks round the curve */
    Paint body, keystone;
} Props3Arch;

Props3Arch props3_arch_default(void);
void props3_arch(Depth3 *d, const Frame3 *f, const Props3Arch *a);

/* A DOOR SLAB: its body, light strips in its key's colour on both faces (a
 * band across, one up each side), a thin glowing trim round each face's
 * edge, dark seams that split it into panels, and on a locked door a glowing
 * plate in the middle. The frame stands at the middle of the slab's foot, x
 * across the doorway, z through the slab; 'half' its half sizes in it. */
typedef struct Props3Door {
    Paint body;              /* the slab (a faint glow keeps it from reading as a hole in the dark) */
    Color key;               /* the strips' and trim's colour: the key's, or the plain door's */
    float strip_glow;        /* the strips' glow (props3_door_strip_glow) */
    float trim_glow;         /* the trim's, at a strip glow of 1.4 */
    bool  locked;            /* the plate in the middle */
    Color seam;
} Props3Door;

Props3Door props3_door_default(Color key, bool locked);
void props3_door(Depth3 *d, const Frame3 *f, Vec3 half, const Props3Door *p);
/* The frame and half sizes for a slab filling the box mins..maxs moved by
 * 'offset' (how far it has slid open): the thin side is its z. */
Frame3 props3_door_frame(Vec3 mins, Vec3 maxs, Vec3 offset, Vec3 *half);
/* The strips' glow: steady for a plain door (1.4) and for a locked one whose
 * key is held (1.8), pulsing at 'time' for one that cannot be opened. */
float props3_door_strip_glow(bool locked, bool may_pass, float time);

/* A KEYCARD hovering and turning over its spot: a flat glowing card with a
 * dark stripe and a chip. */
typedef struct Props3Keycard {
    float hover, bob, bob_rate;   /* metres over the spot, metres up and down, radians a second */
    float spin_rate;              /* radians a second */
    float tilt;                   /* radians it leans, to catch the light */
    float glow;
    Paint stripe, chip;
} Props3Keycard;

Props3Keycard props3_keycard_default(void);
void props3_keycard(Depth3 *d, Vec3 spot, Color key, float time, const Props3Keycard *k);

/* PICKUP BOXES, standing on the frame (props3_pickup_frame bobs and turns one). */
typedef struct Props3Health {
    Vec3  half;
    Paint body, cross, handle;
} Props3Health;

typedef struct Props3Ammo {
    Vec3  half;
    int   rounds;            /* round tips standing in the open top */
    Paint body, band, rounds_paint, lid;
} Props3Ammo;

Props3Health props3_health_default(void);
Props3Ammo   props3_ammo_default(void);
void props3_health(Depth3 *d, const Frame3 *f, const Props3Health *h);
void props3_ammo(Depth3 *d, const Frame3 *f, const Props3Ammo *a);
/* The frame of a pickup on 'spot' at 'time': lifted by 'lift' (systems/pickups3d.h's
 * pickups3_bob gives it) and turned by 'yaw'. */
Frame3 props3_pickup_frame(Vec3 spot, float lift, float yaw);

/* A LAMP POST: a pole, an arm (or none) and a glowing lamp. It returns the
 * light it gives, for the caller to add to the scene (Depth3Scene.lights). */
typedef struct Props3Lamp {
    float height, pole_radius;
    float arm;               /* metres the lamp hangs out from the pole (0: on top) */
    Paint pole;
    Color light;             /* the lamp's colour (HDR) */
    float glow;              /* the lamp's own glow */
    float light_radius;      /* the light's reach, metres */
    float light_strength;    /* x 'light' for the scene's light */
} Props3Lamp;

Props3Lamp props3_lamp_default(void);
Depth3Light props3_lamp_post(Depth3 *d, Vec3 base, float yaw, const Props3Lamp *l);

/* ---- Rigs (render3d/props3d_rig.c) ---------------------------------------------
 *
 * A POSE is a short list of joint angles (radians; a limb's pitch is
 * positive BACK, forward negative) and two lengths. A game makes one from
 * what its creature is doing (props3_pose_walk...), may MIX two (so one
 * action flows into the next), and draws the rig in it. The rig is a tree of
 * frames from the root (at the feet, facing its z): the hips, the spine, the
 * shoulders and the neck from it, each limb from its joint. */

typedef enum Props3Joint {
    PROPS3_HUNCH,            /* the torso bent forward at the waist */
    PROPS3_FALL,             /* the whole body tipped back about the feet (pi/2: lying) */
    PROPS3_LEG_L, PROPS3_LEG_R, PROPS3_KNEE_L, PROPS3_KNEE_R,
    PROPS3_ARM_L, PROPS3_ARM_R, PROPS3_ELBOW_L, PROPS3_ELBOW_R,
    PROPS3_SPLAY,            /* the arms turned out to the sides */
    PROPS3_HEAD_ROLL, PROPS3_HEAD_PITCH, PROPS3_JAW,
    PROPS3_SWAY,             /* a lean from side to side */
    PROPS3_BOB,              /* metres up or down */
    PROPS3_JOINTS
} Props3Joint;

typedef struct Props3Pose {
    float v[PROPS3_JOINTS];
} Props3Pose;

/* Walking: 'phase' the walk cycle (radians: a full turn is two steps),
 * 'stride' 0 standing (an idle sway, breathing with the phase) .. 1 a full stride. */
Props3Pose props3_pose_walk(float phase, float stride);
/* An attack, 't' 0..1 through it: the arms raised through the wind-up (to
 * 'windup'), brought down hard, then back. */
Props3Pose props3_pose_attack(float phase, float t, float windup);
/* A flinch, 't' 0..1 through it: thrown back and recovering. */
Props3Pose props3_pose_hurt(float phase, float t);
/* Going down, 't' 0..1: the knees buckle, then over onto its back. */
Props3Pose props3_pose_dead(float phase, float t);
/* 'a' to 'b' by 'k' (0: a, 1: b), joint by joint. */
Props3Pose props3_pose_mix(const Props3Pose *a, const Props3Pose *b, float k);

typedef struct Props3Humanoid {
    float scale;             /* 1: about 1.8 m tall */
    float hunch;             /* added to the pose's (a stoop) */
    float reach;             /* added to both arms' (negative: held out ahead, a sleepwalker's reach) */
    float glow;              /* a faint glow of its own on every part, so it reads in the dark */
    float hurt;              /* 0..1: a hit's flash */
    Paint skin, shirt, trousers, shoes, eyes;
} Props3Humanoid;

Props3Humanoid props3_humanoid_default(void);
void props3_humanoid(Depth3 *d, const Frame3 *root, const Props3Humanoid *h, const Props3Pose *pose);

/* A four-legged creature: a body along its z, a neck and head, four legs and a tail. */
typedef struct Props3QuadPose {
    float phase;             /* the gait's cycle, radians */
    float stride;            /* 0 standing .. 1 a full trot */
    float lunge;             /* 0..1: a bite, the head thrust forward and down */
    float fall;              /* 0 standing .. 1 lying on its side */
    float head_pitch;        /* radians, positive down */
} Props3QuadPose;

typedef struct Props3Quadruped {
    float length;            /* the body, metres */
    float height;            /* to the top of the back */
    float glow, hurt;
    Paint body, belly, legs, eyes, teeth;
} Props3Quadruped;

Props3Quadruped props3_quadruped_default(void);
void props3_quadruped(Depth3 *d, const Frame3 *root, const Props3Quadruped *q, const Props3QuadPose *pose);
