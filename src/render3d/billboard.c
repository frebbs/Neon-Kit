/* =============================================================================
 * render3d/billboard.c: upright pictures in a 3D view (see billboard.h)
 *
 * The bottom middle and the top middle are projected; the picture's height
 * on the screen is the distance between them (so a picture seen from above
 * looks shorter, as a real upright thing does), and its width is its width
 * in the world times the perspective at its base. Two textured triangles
 * draw it.
 * ============================================================================= */

#include "render3d/billboard.h"

#include <SDL3/SDL.h>

bool billboard3_draw(Renderer *r, const View3 *v, const Texture *tex, Vec3 base, float width, float height,
                     Vec2 uv0, Vec2 uv1, Color tint)
{
    if (tex == NULL || tex->gpu_texture == NULL) return false;
    Vec2 bottom, top;
    float depth = 0.0f;
    if (!view3_project(v, base, &bottom, &depth)) return false;
    if (!view3_project(v, vec3_add(base, vec3(0.0f, height, 0.0f)), &top, NULL)) return false;
    const float half = width * 0.5f * v->focal / depth;
    const Vec2 bl = vec2(bottom.x - half, bottom.y), br = vec2(bottom.x + half, bottom.y);
    const Vec2 tl = vec2(top.x - half, top.y), tr = vec2(top.x + half, top.y);
    const Vec2 t_tl = uv0, t_br = uv1, t_tr = vec2(uv1.x, uv0.y), t_bl = vec2(uv0.x, uv1.y);
    renderer_textured_triangle(r, tex, tl, tr, br, t_tl, t_tr, t_br, tint);
    renderer_textured_triangle(r, tex, tl, br, bl, t_tl, t_br, t_bl, tint);
    return true;
}
