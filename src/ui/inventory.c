/* =============================================================================
 * ui/inventory.c: the things a player carries (see inventory.h)
 * ============================================================================= */

#include "ui/inventory.h"

#include <SDL3/SDL.h>
#include "render/neon.h"

void inventory_clear(Inventory *inv)
{
    inv->count = 0;
    inv->selected = -1;
}

bool inventory_add(Inventory *inv, int item)
{
    if (inv->count >= INVENTORY_MAX) return false;
    inv->items[inv->count++] = item;
    return true;
}

bool inventory_remove(Inventory *inv, int item)
{
    for (int i = 0; i < inv->count; i++) {
        if (inv->items[i] != item) continue;
        /* Close the gap: every later item moves down one place. */
        for (int k = i; k < inv->count - 1; k++) inv->items[k] = inv->items[k + 1];
        inv->count--;
        inv->selected = -1;
        return true;
    }
    return false;
}

int inventory_count_of(const Inventory *inv, int item)
{
    int n = 0;
    for (int i = 0; i < inv->count; i++) n += inv->items[i] == item;
    return n;
}

Vec2 inventory_slot_center(const InventoryBar *bar, int index)
{
    const int slots = SDL_clamp(bar->slots, 1, INVENTORY_MAX);
    const float step = bar->slot + bar->gap, total = (float)slots * step - bar->gap;
    const Vec2 base = hud_place(bar->anchor, bar->margin_x, bar->margin_y);
    /* Anchors are numbered in rows of three (ui/hud.h): '% 3' is the
     * column (left, centre, right), '/ 3' the row (top, middle, bottom).
     * The row of slots grows INTO the screen from its anchor. */
    const int column = (int)bar->anchor % 3, row = (int)bar->anchor / 3;
    const float left = column == 0 ? base.x : column == 1 ? base.x - total * 0.5f : base.x - total;
    const float y = row == 0 ? base.y + bar->slot * 0.5f : row == 1 ? base.y : base.y - bar->slot * 0.5f;
    return vec2(left + bar->slot * 0.5f + (float)index * step, y);
}

int inventory_slot_at(const InventoryBar *bar, Vec2 p)
{
    const int slots = SDL_clamp(bar->slots, 1, INVENTORY_MAX);
    for (int i = 0; i < slots; i++) {
        const Vec2 c = inventory_slot_center(bar, i);
        if (SDL_fabsf(p.x - c.x) <= bar->slot * 0.5f && SDL_fabsf(p.y - c.y) <= bar->slot * 0.5f) return i;
    }
    return -1;
}

void inventory_draw_slots(const Inventory *inv, const InventoryBar *bar, Renderer *r, Color color, float line_width)
{
    const int slots = SDL_clamp(bar->slots, 1, INVENTORY_MAX);
    const float h = bar->slot * 0.5f;
    for (int i = 0; i < slots; i++) {
        const Vec2 c = inventory_slot_center(bar, i);
        const Color line = color_scale(color, i == inv->selected ? 1.0f : i < inv->count ? 0.6f : 0.3f);
        renderer_rect(r, c, bar->slot, bar->slot, (Color){ 0.0f, 0.0f, 0.02f, 0.8f });
        neon_line(r, vec2(c.x - h, c.y - h), vec2(c.x + h, c.y - h), line_width, line);
        neon_line(r, vec2(c.x + h, c.y - h), vec2(c.x + h, c.y + h), line_width, line);
        neon_line(r, vec2(c.x + h, c.y + h), vec2(c.x - h, c.y + h), line_width, line);
        neon_line(r, vec2(c.x - h, c.y + h), vec2(c.x - h, c.y - h), line_width, line);
    }
}
