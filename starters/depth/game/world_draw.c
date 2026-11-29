/* =============================================================================
 * game/world_draw.c: a frame: the lit 3D pass, then the HUD on top
 *
 * ONE Depth3 for the whole run (render3d/depth3d.h): it owns GPU objects, so
 * it is made the first time a frame has a GPU and released by the
 * GAME_GPU_SHUTDOWN hook (game/game_info.h). Each frame: depth3_begin, the
 * sky and the world (game/scene_draw.c), depth3_end_casters (what follows
 * casts no shadow), the gun, then depth3_end with the Depth3Scene: the eye,
 * the sun, the fog, the sky, shadows and the point lights. Whatever is drawn
 * after it in the 2D batch lies on top: the HUD (ui/hud.h, render/font.h).
 * A collecting renderer (the tests) has no GPU: only the HUD is drawn.
 * ============================================================================= */
#include "game/world.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/game_info.h"   /* scene_gpu_shutdown */
#include "game/scene.h"
#include "render/font.h"
#include "ui/hud.h"

/* File-scope ('static'): one pass for the run, outside the World, which stays plain data. */
static Depth3 g_depth;
static bool   g_depth_tried;

static Depth3 *depth_for(Renderer *r)
{
    SDL_GPUDevice *gpu = renderer_gpu(r);   /* NULL for a collecting renderer */
    if (gpu == NULL) return NULL;
    if (!g_depth_tried) {
        g_depth_tried = true;
        (void)depth3_init(&g_depth, gpu);   /* the engine's look (depth3_look_default). YOUR GAME: depth3_set_look */
    }
    return &g_depth;
}

void scene_gpu_shutdown(struct SDL_GPUDevice *gpu)
{
    (void)gpu;
    depth3_shutdown(&g_depth);
    g_depth_tried = false;
}

static void add_light(Depth3Scene *s, Vec3 pos, float radius, Color c)
{
    if (s->light_count < DEPTH3_MAX_LIGHTS) s->lights[s->light_count++] = (Depth3Light){ pos, radius, c };
}

/* The light and the air: a late afternoon. The colours are design; the numbers are tuned. */
static void fill_scene(Depth3Scene *s, const World *w, Vec3 eye, float yaw, float pitch, float time)
{
    SDL_memset(s, 0, sizeof *s);   /* sizeof *s: the struct it points to, not the pointer */
    s->eye = eye;
    s->yaw = yaw;
    s->pitch = pitch;
    s->fov_x = tune.fov_degrees * SDL_PI_F / 180.0f;
    s->near = tune.eye_near;
    s->time = time;
    s->fog = (Color){ 0.46f, 0.52f, 0.62f, 1 };
    s->fog_density = tune.fog_density;
    s->fog_falloff = tune.fog_falloff;
    s->sun_dir = vec3(0.45f, 0.72f, -0.40f);   /* from the south-east: it lights the yard's far wall */
    s->sun = (Color){ 1.25f, 1.08f, 0.88f, 1 };
    s->sun_scatter = tune.sun_scatter;
    s->ambient = (Color){ 0.10f, 0.11f, 0.13f, 1 };
    s->sky_up = (Color){ 0.10f, 0.13f, 0.18f, 1 };
    s->sky = DEPTH3_SKY_ATMOSPHERE;
    s->sky_zenith = (Color){ 0.20f, 0.36f, 0.68f, 1 };
    s->cloud_speed = tune.cloud_speed;
    s->cloud_cover = tune.cloud_cover;
    s->shadow_map_size = tune.shadow_map_size;
    s->shadow_range = tune.shadow_range;
    s->shadow_far_range = tune.shadow_far_range;
    s->shadow_depth = tune.shadow_depth;
    s->shadow_normal_bias = tune.shadow_normal_bias;
    s->shadow_slope_bias = tune.shadow_slope_bias;
    s->shadow_strength = tune.shadow_strength;
    for (int i = 0; i < FLASH_MAX; i++) {   /* the blasts, fading */
        const BlastFlash *f = &w->flashes[i];
        const float k = 1.0f - f->age / SDL_max(tune.blast_light_time, 0.01f);
        if (f->active && k > 0.0f) add_light(s, f->pos, f->radius * 3.0f, (Color){ 4.0f * k, 2.2f * k, 0.8f * k, 1 });
    }
    if (w->shot_age < tune.tracer_time) add_light(s, w->shot_from, 6.0f, (Color){ 0.8f, 1.6f, 2.0f, 1 });   /* the muzzle */
    for (int i = 0; i < w->level.light_count; i++) add_light(s, w->level.lights[i].pos, w->level.lights[i].radius, w->level.lights[i].color);
}

/* ---- The HUD ------------------------------------------------------------------------- */

static const Color HUD = { 0.35f, 0.95f, 1.0f, 1.0f };
static const Color HOT = { 1.0f, 0.35f, 0.3f, 1.0f };

static void hud_vitals(const World *w, Renderer *r, float size)
{
    const float m = tune.hud_margin, cx = (float)GAME_WIDTH * 0.5f, cy = (float)GAME_HEIGHT * 0.5f;
    char text[64];   /* snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "%07d", w->score);
    font_draw_text(r, text, vec2(m, tune.hud_text_y), size, FONT_ALIGN_LEFT, HUD);
    snprintf(text, sizeof text, "HI %07d", SDL_max(w->hi_score, w->score));
    font_draw_text(r, text, vec2(cx, tune.hud_text_y), size, FONT_ALIGN_CENTER, HUD);
    snprintf(text, sizeof text, "WAVE %d   LIVES %d", w->wave, w->lives);
    font_draw_text(r, text, vec2((float)GAME_WIDTH - m, tune.hud_text_y), size, FONT_ALIGN_RIGHT, HUD);
    snprintf(text, sizeof text, "HEALTH %d", w->player.health);
    font_draw_text(r, text, vec2(m, (float)GAME_HEIGHT - m - size), size * 1.2f, FONT_ALIGN_LEFT, w->player.health <= 25 ? HOT : HUD);
    if (keys3_has(w->player.keys, LEVEL_RED_KEY)) {   /* the red card, above the health */
        renderer_rect(r, vec2(m + size * 1.2f, (float)GAME_HEIGHT - m - size * 3.2f), size * 2.2f, size * 1.4f, level_key_color(LEVEL_RED_KEY));
    }
    if (w->player.alive && w->phase == PHASE_PLAYING) {   /* the crosshair */
        const float s = tune.crosshair_size, g = s * 0.35f;
        renderer_line(r, vec2(cx - s, cy), vec2(cx - g, cy), 2.0f, HUD);
        renderer_line(r, vec2(cx + g, cy), vec2(cx + s, cy), 2.0f, HUD);
        renderer_line(r, vec2(cx, cy - s), vec2(cx, cy - g), 2.0f, HUD);
        renderer_line(r, vec2(cx, cy + g), vec2(cx, cy + s), 2.0f, HUD);
    }
}

static void hud_words(const World *w, Renderer *r, float size)
{
    const float cx = (float)GAME_WIDTH * 0.5f, cy = (float)GAME_HEIGHT * 0.5f, big = tune.hud_message_size;
    const float left = tune.message_time - w->message_age;
    if (w->message != MSG_NONE && left > 0.0f) {
        Color c = level_key_color(LEVEL_RED_KEY);
        c.a = SDL_clamp(left / 0.6f, 0.0f, 1.0f);   /* fades out over its last 0.6 s */
        font_draw_text(r, w->message == MSG_NEED_KEY ? "YOU NEED THE RED KEY" : "RED KEY", vec2(cx, cy + big * 1.3f), size * 1.3f,
                       FONT_ALIGN_CENTER, c);
    }
    if (w->phase == PHASE_GAME_OVER) {
        font_draw_text(r, "GAME OVER", vec2(cx, cy - big * 0.5f), big, FONT_ALIGN_CENTER, HOT);
        if (w->phase_time >= tune.game_over_input_delay) {
            font_draw_text(r, "FIRE: PLAY AGAIN   ESC: TITLE", vec2(cx, cy + big * 0.9f), big * 0.35f, FONT_ALIGN_CENTER, HUD);
        }
    } else if (w->phase == PHASE_WAVE_CLEAR) {
        font_draw_text(r, "THE WAY OUT", vec2(cx, cy - big * 0.5f), big * 0.8f, FONT_ALIGN_CENTER, (Color){ 0.3f, 1.0f, 0.55f, 1 });
    } else if (!w->player.alive) {
        font_draw_text(r, "DOWN", vec2(cx, cy - big * 0.5f), big * 0.8f, FONT_ALIGN_CENTER, HOT);
    }
    if (w->player.hurt_flash > 0.0f) {   /* a red veil after a hit */
        renderer_rect(r, vec2(cx, cy), (float)GAME_WIDTH, (float)GAME_HEIGHT, (Color){ 0.8f, 0.05f, 0.02f, 0.25f * w->player.hurt_flash });
    }
}

/* ---- The frame ------------------------------------------------------------------------ */

void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    (void)art;   /* no pictures: everything is vectors (game/art.def) */
    (void)ui_tick;
    Depth3 *d = depth_for(r);
    if (d != NULL && depth3_begin(d, r)) {
        const float yaw = world_yaw(w, alpha), pitch = world_pitch(w, alpha), time = w->time + alpha * GAME_TICK_DT;
        Vec3 eye = world_eye(w, alpha), right, up;
        depth3_camera_axes(yaw, pitch, NULL, &right, &up);
        /* The screen shake (render/shake.h) moves the eye a little along the view's right and up. */
        const Vec2 shake = shake_offset(&w->shake, tune.shake_max, w->shake_strength, w->time);
        eye = vec3_add(eye, vec3_add(vec3_scale(right, shake.x * 0.002f), vec3_scale(up, -shake.y * 0.002f)));
        scene_draw_sky(d, eye);
        scene_draw_world(d, w, eye, alpha);
        depth3_end_casters(d);
        scene_draw_gun(d, w, eye, yaw, pitch);
        Depth3Scene scene;
        fill_scene(&scene, w, eye, yaw, pitch, time);
        depth3_end(d, r, &scene);
    }
    const float size = hud_size(r, tune.hud_text_size, tune.hud_large_scale);
    hud_vitals(w, r, size);
    hud_words(w, r, size);
}
