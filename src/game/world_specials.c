/* =============================================================================
 * game/world_specials.c: the five SPECIALS (DESIGN.md 4, "Scoring and
 * rewards"; the data is game/rewards.h)
 *
 * A special capsule puts a random special into the first free of three
 * slots. USE fires slot 1 and the others move up one: a single button, no
 * choosing in the heat of it (the order you picked them up is the order you
 * get them).
 *
 *   PRUNE WAVE   every crystal in the root zone is cleared (blooms burst).
 *   SEED MINE    left where the Pruner is. The first Coil HEAD to touch it
 *                loses its first tune.mine_segments segments, plate or not.
 *   STASIS       no Coil moves and none enters for tune.stasis_time seconds
 *                (world.c asks rewards.stasis). Creatures fly on, and a
 *                frozen Coil still destroys the Pruner on touch.
 *   LUMEN BURST  everything within tune.burst_radius of the Pruner: Coil
 *                segments and creatures are destroyed, crystals take
 *                burst_crystal_damage hits; a great flash of light.
 *   GUARDIAN     a drone orbits the Pruner for tune.drone_time seconds and
 *                destroys the segment or creature it touches (one hit every
 *                drone_hit_gap).
 *
 * A special never leaves crystals where it destroys segments (as the lance
 * and a bloom's burst: it would only fill the lane it cleared). Against the
 * Lattice Wyrm a special counts as a SHOT on each segment it reaches, so
 * plates still glance and cores break; only the mine blows straight through.
 * The other guardians (world_bosses.c): the burst and the drone count as a
 * shot on the weak point if they reach it, the burst also takes the
 * Matriarch's seeds and cuts Tanglewood's vines in reach, a mine cuts the
 * vine that grows onto it, and STASIS freezes the guardian too.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/tuning.h"

static const Color PRUNE_SPARK = { 0.5f, 1.0f, 0.6f, 1.0f };    /* fresh green (art direction: colours stay in code) */
static const Color MINE_SPARK  = { 1.0f, 0.75f, 0.3f, 1.0f };   /* amber */
static const Color BURST_SPARK = { 1.0f, 0.95f, 0.7f, 1.0f };   /* lumen gold-white */
static const Color DRONE_SPARK = { 0.5f, 0.9f, 1.0f, 1.0f };    /* the Pruner's cyan */

bool specials_gain(World *w, SpecialType type)
{
    for (int i = 0; i < SPECIAL_SLOTS; i++) {
        if (w->rewards.slots[i] != SPECIAL_NONE) continue;
        w->rewards.slots[i] = (Uint8)type;
        world_emit(w, EVT_SPECIAL_GAINED, (int)type, w->pruner.pos.x);
        return true;
    }
    return false;
}

/* A special reaches segment 'seg': a plain one is destroyed, leaving no
 * crystal; a segment of the Wyrm takes it as a shot (guardian_shot knows
 * about plates, cores and the head's armour). */
static void strike_segment(World *w, int seg)
{
    if (w->coils.segs[seg].kind != SEG_PLAIN) guardian_shot(w, seg);
    else world_destroy_segment(w, seg, false);
}

/* Every living segment within 'radius' of 'centre', written into out[0..max-1];
 * returns how many. They are COLLECTED first and struck after: destroying one
 * can split its Coil, which changes the Coil list we would be walking. */
static int segments_near(const World *w, Vec2 centre, float radius, int *out, int max)
{
    int count = 0;
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &w->coils.coils[k];
        if (!c->active) continue;
        for (int s = c->first; s < c->first + c->count && count < max; s++) {
            Vec2 d = vec2_sub(coil_segment_pos(&w->coils, s, c->progress), centre);
            if (d.x * d.x + d.y * d.y <= radius * radius) out[count++] = s;
        }
    }
    return count;
}

/* --- PRUNE WAVE ----------------------------------------------------------- */

static void prune_wave(World *w)
{
    /* Blooms are remembered and burst AFTER the sweep, so a burst can't
     * damage crystals the sweep is about to clear anyway. */
    enum { BLOOM_MAX = GRID_COLS * GRID_ROWS };   /* every cell could be one: none is left unburst */
    struct { int col, row; } blooms[BLOOM_MAX];
    int bloom_count = 0, cleared = 0;
    for (int row = grid_root_row(); row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) {
            if (!grid_has_crystal(&w->grid, col, row)) continue;
            if (w->grid.cells[row][col] == CELL_BLOOM && bloom_count < BLOOM_MAX) {
                blooms[bloom_count].col = col;
                blooms[bloom_count++].row = row;
            }
            if (w->grid.cells[row][col] == CELL_THORN) w->grid.barren[row][col] = true;   /* as when a shot breaks one */
            w->grid.regrow[row][col] = 0;
            w->grid.cells[row][col]  = CELL_EMPTY;
            w->grid.hp[row][col]     = 0;
            w->grid.blight[row][col] = false;
            w->grid.dimmed[row][col] = false;
            particles_debris(&w->particles, grid_cell_center(col, row), PRUNE_SPARK, 5);
            cleared++;
        }
    }
    world_add_score(w, tune.score_crystal * cleared, w->pruner.pos.x);
    for (int i = 0; i < bloom_count; i++) world_bloom_burst(w, blooms[i].col, blooms[i].row);
    w->rewards.prune_flash = tune.prune_flash_time;
    world_add_trauma(w, tune.trauma_bloom);
}

/* --- SEED MINE ------------------------------------------------------------ */

static void place_mine(World *w)
{
    SeedMine *slot = &w->rewards.mines[0];
    for (int i = 0; i < MINE_MAX; i++) {
        SeedMine *m = &w->rewards.mines[i];
        if (!m->active) {            /* a free slot */
            slot = m;
            break;
        }
        if (m->life < slot->life) slot = m;   /* all in use: the one nearest its end makes way */
    }
    *slot = (SeedMine){ .active = true, .pos = w->pruner.pos, .life = tune.mine_life };
}

/* A head touched mine 'm': the Coil loses its first tune.mine_segments
 * segments. Shooting a head makes the segment behind it the head of a new
 * Coil (coil_shoot), which is always the NEXT index of the segment array:
 * so we walk up the indices for as long as each one is a head. */
static void trip_mine(World *w, SeedMine *m, int head)
{
    int lost = 0;
    /* Stop at the end of THIS Coil's own slice: past it, the next index is
     * the head of whichever Coil was made next, which is not ours to shoot. */
    const Coil *coil = coil_of(&w->coils, head);
    const int end = coil != NULL ? coil->first + coil->count : head;
    for (int seg = head; lost < tune.mine_segments && seg < end && coil_is_head(&w->coils, seg); seg++) {
        world_destroy_segment(w, seg, false);
        lost++;
    }
    m->active = false;
    particles_explosion(&w->particles, m->pos, MINE_SPARK);
    world_add_trauma(w, tune.trauma_bloom);
    world_emit(w, EVT_MINE_TRIPPED, lost, m->pos.x);
}

static void update_mines(World *w, float dt)
{
    for (int i = 0; i < MINE_MAX; i++) {
        SeedMine *m = &w->rewards.mines[i];
        if (!m->active) continue;
        m->life -= dt;
        if (m->life <= 0.0f) {
            m->active = false;
            continue;
        }
        for (int k = 0; k < COIL_MAX; k++) {
            const Coil *c = &w->coils.coils[k];
            if (!c->active) continue;
            Vec2 d = vec2_sub(coil_segment_pos(&w->coils, c->first, c->progress), m->pos);
            if (d.x * d.x + d.y * d.y > tune.mine_radius * tune.mine_radius) continue;
            trip_mine(w, m, c->first);
            break;   /* the Coil list has changed, and the mine is spent */
        }
    }
}

/* --- LUMEN BURST ---------------------------------------------------------- */

static void burst_crystals(World *w, Vec2 centre)
{
    for (int row = 0; row < GRID_ROWS; row++) {
        for (int col = 0; col < GRID_COLS; col++) {
            Vec2 at = grid_cell_center(col, row), d = vec2_sub(at, centre);
            if (d.x * d.x + d.y * d.y > tune.burst_radius * tune.burst_radius) continue;
            for (int hit = 0; hit < tune.burst_crystal_damage && grid_has_crystal(&w->grid, col, row); hit++) {
                bool bloom = w->grid.cells[row][col] == CELL_BLOOM;
                if (!grid_damage(&w->grid, col, row)) continue;
                particles_debris(&w->particles, at, BURST_SPARK, 4);
                world_add_score(w, tune.score_crystal, at.x);
                if (bloom) world_bloom_burst(w, col, row);
            }
        }
    }
}

static void lumen_burst(World *w)
{
    const Vec2 centre = w->pruner.pos;
    int segs[COIL_SEG_MAX];
    int count = segments_near(w, centre, tune.burst_radius, segs, COIL_SEG_MAX);
    for (int i = 0; i < count; i++) strike_segment(w, segs[i]);
    /* Creatures: each is hit where it is, again and again until none is
     * left in the radius (an Elite takes several). The count is capped so
     * a mistake in a radius can never hang the game. */
    for (int guard = 0; guard < 64; guard++) {
        int m = moth_at(&w->moths, centre, tune.burst_radius), s = sower_at(&w->critters, centre, tune.burst_radius);
        int o = wisp_at(&w->critters, centre, tune.burst_radius), v = weaver_at(&w->critters, centre, tune.burst_radius);
        if (m >= 0)      creatures_shot(w, w->moths.moths[m].pos);
        else if (s >= 0) creatures_shot(w, w->critters.sowers[s].pos);
        else if (o >= 0) creatures_shot(w, w->critters.wisps[o].pos);
        else if (v >= 0) creatures_shot(w, w->critters.weavers[v].pos);
        else break;
    }
    bosses_blast(w, centre, tune.burst_radius);   /* a guardian's seeds or vines in reach; its weak point takes it as a shot */
    burst_crystals(w, centre);
    particles_explosion(&w->particles, centre, BURST_SPARK);
    w->rewards.burst_flash = tune.burst_flash_time;
    w->rewards.burst_at    = centre;
    world_add_trauma(w, tune.trauma_lance);
}

/* --- GUARDIAN (the drone) ------------------------------------------------- */

static Vec2 drone_place(const World *w)
{
    float a = w->rewards.drone_angle;
    return vec2_add(w->pruner.pos, vec2(SDL_cosf(a) * tune.drone_radius, SDL_sinf(a) * tune.drone_radius));
}

static void launch_drone(World *w)
{
    Rewards *rw = &w->rewards;
    rw->drone_time = tune.drone_time;   /* (a second one while the first flies just refills its time) */
    rw->drone_cool = 0.0f;
    rw->drone_pos  = rw->drone_prev = drone_place(w);
}

static void update_drone(World *w, float dt)
{
    Rewards *rw = &w->rewards;
    if (rw->drone_time <= 0.0f) return;
    rw->drone_prev   = rw->drone_pos;
    rw->drone_angle += tune.drone_spin * dt;
    rw->drone_pos    = drone_place(w);
    if (w->phase != PHASE_PLAYING) return;   /* between waves it circles but its time doesn't run */
    rw->drone_time -= dt;
    rw->drone_cool -= dt;
    if (rw->drone_cool > 0.0f || !w->pruner.alive) return;
    int seg = coil_segment_at(&w->coils, rw->drone_pos, tune.drone_hit_radius);
    if (seg >= 0) strike_segment(w, seg);
    else if (!creatures_shot(w, rw->drone_pos) && !bosses_shot(w, rw->drone_pos)) return;   /* nothing there (a guardian takes it as a shot) */
    particles_sparks(&w->particles, rw->drone_pos, DRONE_SPARK, 6, -1.0f);
    rw->drone_cool = tune.drone_hit_gap;
}

/* --- ARC -------------------------------------------------------------------- */

/* Lightning leaps from the Pruner to the nearest tune.arc_segments Coil
 * segments within tune.arc_range and destroys them. The points it struck are
 * kept for the drawing. */
static void arc_strike(World *w)
{
    Rewards *rw = &w->rewards;
    int near[COIL_SEG_MAX];
    float dist[COIL_SEG_MAX];
    int count = 0;
    const float range2 = tune.arc_range * tune.arc_range;
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &w->coils.coils[k];
        if (!c->active) continue;
        for (int s = c->first; s < c->first + c->count && count < COIL_SEG_MAX; s++) {
            const Vec2 d = vec2_sub(coil_segment_pos(&w->coils, s, c->progress), w->pruner.pos);
            const float d2 = d.x * d.x + d.y * d.y;
            if (d2 <= range2) { near[count] = s; dist[count++] = d2; }
        }
    }
    /* The nearest few: pick the smallest distance again and again (a tiny selection, so no sort needed). */
    const int want = SDL_min(tune.arc_segments, ARC_MAX);
    int chosen[ARC_MAX], picked = 0;
    rw->arc_count = 0;
    while (picked < want && picked < count) {
        int best = -1;
        for (int i = 0; i < count; i++) {
            if (near[i] >= 0 && (best < 0 || dist[i] < dist[best])) best = i;
        }
        chosen[picked++] = near[best];
        rw->arc_to[rw->arc_count++] = coil_segment_pos(&w->coils, near[best], 0.5f);
        near[best] = -1;
    }
    for (int i = 0; i < picked; i++) strike_segment(w, chosen[i]);   /* collected first: a strike can split a Coil */
    rw->arc_flash = 0.35f;
    world_add_trauma(w, tune.trauma_lance);
}

/* --- using them ------------------------------------------------------------ */

void specials_use(World *w)
{
    Rewards *rw = &w->rewards;
    const SpecialType type = (SpecialType)rw->slots[0];
    if (type == SPECIAL_NONE) return;
    for (int i = 0; i + 1 < SPECIAL_SLOTS; i++) rw->slots[i] = rw->slots[i + 1];   /* the rack moves up */
    rw->slots[SPECIAL_SLOTS - 1] = SPECIAL_NONE;
    world_emit(w, EVT_SPECIAL_USED, (int)type, w->pruner.pos.x);
    switch (type) {
    case SPECIAL_PRUNE:  prune_wave(w); break;
    case SPECIAL_MINE:   place_mine(w); break;
    case SPECIAL_STASIS: rw->stasis = tune.stasis_time; break;
    case SPECIAL_BURST:  lumen_burst(w); break;
    case SPECIAL_DRONE:  launch_drone(w); break;
    case SPECIAL_ARC:    arc_strike(w); break;
    case SPECIAL_SHIELD: shield_raise(w); break;
    case SPECIAL_NONE:
    case SPECIAL_COUNT:
    default: break;
    }
}

void specials_update(World *w, float dt)
{
    Rewards *rw = &w->rewards;
    rw->burst_flash = SDL_max(0.0f, rw->burst_flash - dt);
    rw->prune_flash = SDL_max(0.0f, rw->prune_flash - dt);
    rw->arc_flash   = SDL_max(0.0f, rw->arc_flash - dt);
    update_drone(w, dt);
    if (w->phase != PHASE_PLAYING) return;   /* only real play uses stasis up or trips a mine */
    rw->stasis = SDL_max(0.0f, rw->stasis - dt);
    update_mines(w, dt);
}
