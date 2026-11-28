/* =============================================================================
 * game/coil.c: Coil movement, following and splitting (see coil.h)
 * ============================================================================= */

#include "game/coil.h"

#include "game/tuning.h"

#include <SDL3/SDL.h>

void coil_field_clear(CoilField *f, float steps_per_second)
{
    SDL_memset(f, 0, sizeof *f);
    f->steps_per_second = steps_per_second;
}

/* A free Coil slot, or NULL if all COIL_MAX are in use. */
static Coil *free_coil(CoilField *f)
{
    for (int i = 0; i < COIL_MAX; i++) {
        if (!f->coils[i].active) return &f->coils[i];
    }
    return NULL;
}

bool coil_spawn(CoilField *f, int length, int row, int side)
{
    return coil_spawn_type(f, length, row, side, COIL_PLAIN);
}

bool coil_spawn_type(CoilField *f, int length, int row, int side, CoilType type)
{
    Coil *c = free_coil(f);
    if (c == NULL || length < 1 || f->seg_used + length > COIL_SEG_MAX) return false;
    c->first  = f->seg_used;
    c->count  = length;
    c->active = true;
    c->progress = 0.0f;
    c->speed    = 1.0f;
    c->frenzy   = 0.0f;
    c->type     = (Uint8)type;
    c->phase_clock = 0.0f;
    f->seg_used += length;
    /* The head starts one cell outside the field and the body queues up
     * behind it, further out: the first steps bring them in one by one. */
    int head_col = side > 0 ? -1 : GRID_COLS;
    for (int i = 0; i < length; i++) {
        CoilSegment *s = &f->segs[c->first + i];
        s->col = s->prev_col = head_col - side * i;
        s->row = s->prev_row = row;
        s->dir_x = side > 0 ? 1 : -1;
        s->dir_y = 1;
        s->kind  = SEG_PLAIN;
        s->armour = 0;
        s->crowned = false;
        s->alive = true;
    }
    return true;
}

/* Above the root zone, a crystal in the cell a head would drop into makes it
 * TURN EARLY: it drops diagonally, one row down and one column back the way
 * it is now going (under its own neck), if that cell is free. Returns true
 * if it did. It always goes DOWN, so it can never circle in one place. */
static bool turn_early(CoilSegment *h, const Grid *g)
{
    int below = h->row + 1;
    if (below >= grid_root_row() || !grid_has_crystal(g, h->col, below)) return false;
    int col = h->col + h->dir_x;   /* dir_x has already been turned round */
    if (grid_blocked(g, col, below)) return false;
    h->col = col;
    h->row = below;
    return true;
}

/* Moves a head one cell on, by the rules at the top of coil.h. Returns true
 * if it turned back up at the bottom row (the Rootline rule). 'root' is a
 * ROOT Coil's head: only the field's edges stop it, so the crystal checks
 * are skipped (it goes straight through crystals and threads). */
static bool step_head(CoilSegment *h, const Grid *g, bool root)
{
    bool bounced = false;
    h->prev_col = h->col;
    h->prev_row = h->row;
    int next = h->col + h->dir_x;
    /* Still entering from outside: the cells out there aren't "blocked",
     * the Coil just keeps coming until it is on the field. If the cell it
     * would enter holds a crystal, it moves one row DOWN outside the field,
     * still facing in, and tries again: turning round out there would send
     * it away for ever. */
    bool outside = h->col < 0 || h->col >= GRID_COLS;
    if (outside) {
        bool entering = next >= 0 && next < GRID_COLS;
        if (entering && !root && grid_blocked(g, next, h->row) && h->row < GRID_ROWS - 1) {
            h->row++;
        } else {
            h->col = next;
        }
        return false;
    }
    /* 'a ? b : c' picks which test applies: a Root Coil only asks "is that
     * still on the field?", the others "is anything in the way?". */
    bool wall = root ? !grid_in_bounds(next, h->row) : grid_blocked(g, next, h->row);
    if (!wall) {
        h->col = next;
        return false;
    }
    /* Blocked: one row on (down, or up when climbing in the root zone),
     * and back the other way along the new row. */
    if (h->dir_y > 0 && h->row >= GRID_ROWS - 1) {
        h->dir_y = -1;            /* the bottom row: turn back up */
        bounced = true;
    } else if (h->dir_y < 0 && h->row <= grid_root_row()) {
        h->dir_y = 1;             /* the top of the root zone: back down, never out of it */
    }
    h->dir_x = -h->dir_x;
    if (h->dir_y > 0 && !root && turn_early(h, g)) return bounced;
    /* Otherwise straight down (or up). A crystal there doesn't stop it: with
     * nowhere else to go, it pushes past. */
    h->row += h->dir_y;
    return bounced;
}

/* One step of Coil 'c': from the tail forwards, each segment takes over the
 * cell (and the directions) of the one in front; then the head moves.
 * Going backwards means every segment is read BEFORE it is overwritten.
 * Returns true if the head turned back up at the bottom row. */
static bool step_coil(CoilField *f, const Coil *c, const Grid *g)
{
    for (int i = c->first + c->count - 1; i > c->first; i--) {
        CoilSegment *s = &f->segs[i], *front = &f->segs[i - 1];
        s->prev_col = s->col;
        s->prev_row = s->row;
        s->col   = front->col;
        s->row   = front->row;
        s->dir_x = front->dir_x;
        s->dir_y = front->dir_y;
    }
    return step_head(&f->segs[c->first], g, c->type == COIL_ROOT);
}

int coil_update(CoilField *f, const Grid *g, float dt)
{
    int bounces = 0;
    for (int k = 0; k < COIL_MAX; k++) {
        Coil *c = &f->coils[k];
        if (!c->active) continue;
        float pace = c->speed;
        c->phase_clock += dt;     /* (only a Phase Coil reads it) */
        if (c->frenzy > 0.0f) {   /* frenzied: faster for a while (world_blight.c starts it) */
            c->frenzy = SDL_max(0.0f, c->frenzy - dt);
            pace *= tune.frenzy_speed;
        }
        c->progress += dt * f->steps_per_second * pace;
        /* 'while', not 'if': a very fast Coil could owe more than one step. */
        while (c->progress >= 1.0f) {
            c->progress -= 1.0f;
            if (step_coil(f, c, g)) bounces++;
        }
    }
    return bounces;
}

int coil_segments_alive(const CoilField *f)
{
    int n = 0;
    for (int k = 0; k < COIL_MAX; k++) {
        if (f->coils[k].active) n += f->coils[k].count;
    }
    return n;
}

bool coil_in_root_zone(const CoilField *f)
{
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &f->coils[k];
        if (!c->active) continue;
        for (int i = c->first; i < c->first + c->count; i++) {
            if (grid_in_root_zone(f->segs[i].row)) return true;
        }
    }
    return false;
}

Vec2 coil_segment_pos(const CoilField *f, int index, float progress)
{
    const CoilSegment *s = &f->segs[index];
    Vec2 from = grid_cell_center(s->prev_col, s->prev_row);
    Vec2 to   = grid_cell_center(s->col, s->row);
    return vec2_lerp(from, to, clampf(progress, 0.0f, 1.0f));
}

/* Is segment 'i' of Coil 'c' under its ghost wave? The band's place is
 * counted in whole segments from the array index, so the wave runs on
 * unbroken across the pieces of a cut Coil. */
static bool ghost_in(const Coil *c, int i)
{
    if (c->type != COIL_PHASE) return false;
    const int period = SDL_max(tune.phase_wave_period, 2);
    float at = SDL_fmodf((float)i - c->phase_clock * tune.phase_wave_speed, (float)period);
    if (at < 0.0f) at += (float)period;   /* fmod keeps the sign of its first argument */
    return at < (float)tune.phase_wave_width;
}

/* The search behind coil_segment_at and coil_segment_at_solid. */
static int segment_at(const CoilField *f, Vec2 p, float radius, bool skip_ghosts)
{
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &f->coils[k];
        if (!c->active) continue;
        for (int i = c->first; i < c->first + c->count; i++) {
            if (skip_ghosts && ghost_in(c, i)) continue;
            Vec2 d = vec2_sub(coil_segment_pos(f, i, c->progress), p);
            if (d.x * d.x + d.y * d.y <= radius * radius) return i;
        }
    }
    return -1;
}

int coil_segment_at(const CoilField *f, Vec2 p, float radius)
{
    return segment_at(f, p, radius, false);
}

int coil_segment_at_solid(const CoilField *f, Vec2 p, float radius)
{
    return segment_at(f, p, radius, true);
}

bool coil_segment_ghost(const CoilField *f, int index)
{
    for (int k = 0; k < COIL_MAX; k++) {
        const Coil *c = &f->coils[k];
        if (c->active && index >= c->first && index < c->first + c->count) return ghost_in(c, index);
    }
    return false;
}

Coil *coil_of(CoilField *f, int index)
{
    for (int k = 0; k < COIL_MAX; k++) {
        Coil *c = &f->coils[k];
        if (c->active && index >= c->first && index < c->first + c->count) return c;
    }
    return NULL;
}

bool coil_is_head(const CoilField *f, int index)
{
    for (int k = 0; k < COIL_MAX; k++) {
        if (f->coils[k].active && f->coils[k].first == index) return true;
    }
    return false;
}

CoilHit coil_shoot(CoilField *f, int index)
{
    CoilHit hit = { .behind = -1 };   /* (every field not named starts at 0 / false) */
    for (int k = 0; k < COIL_MAX; k++) {
        Coil *c = &f->coils[k];
        if (!c->active || index < c->first || index >= c->first + c->count) continue;
        CoilSegment *s = &f->segs[index];
        hit.hit  = true;
        hit.head = index == c->first;
        hit.col  = s->col;
        hit.row  = s->row;
        hit.pos  = coil_segment_pos(f, index, c->progress);
        hit.type = c->type;
        s->alive = false;
        /* The piece BEHIND the hole becomes a Coil of its own. Nothing is
         * copied: it is the same segments, seen through a new slice. */
        int behind = c->first + c->count - (index + 1);
        if (behind > 0) {
            Coil *tail = free_coil(f);
            if (tail != NULL) {
                tail->first  = index + 1;
                tail->count  = behind;
                tail->active = true;
                tail->progress = c->progress;   /* the same clock and pace as before the cut */
                tail->speed    = c->speed;
                tail->frenzy   = c->frenzy;
                tail->type     = c->type;       /* an Armoured, Phase or Root Coil's pieces stay that */
                tail->phase_clock = c->phase_clock;
                hit.split  = !hit.head;
                hit.behind = index + 1;
            }
            /* (No free slot: the piece behind is lost with the segment.
             * COIL_MAX is sized so that can't happen in a real wave.) */
        }
        /* The piece in FRONT keeps the slice before the hole. */
        c->count = index - c->first;
        if (c->count == 0) c->active = false;
        return hit;
    }
    return hit;
}
