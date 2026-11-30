/* =============================================================================
 * game/world_draw.c: the frame of Neon Halls: the lit 3D pass, then the HUD
 *
 * One Depth3 for the whole run (render3d/depth3d.h), made on the first
 * frame that has a GPU and released by the GAME_GPU_SHUTDOWN hook. Each
 * frame: the scene's light and air (Depth3Scene: the sun, the fog, the sky,
 * shadows, and the nearest point lights: the rooms' lamps, the courtyard's
 * lamp posts, the blasts, the muzzle), the world (game/scene_draw.c), the
 * gun in hand, then the HUD (game/hud_draw.c) on top. A collecting renderer
 * (the tests) has no GPU: only the HUD is drawn.
 * ============================================================================= */
#include "game/world.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/game_info.h"   /* halls_gpu_shutdown */
#include "game/scene.h"
#include "game/depth_demo.h"   /* off unless NEON_HALLS_DEPTH_DEMO is set */
#include "game/lights_demo.h"  /* off unless NEON_HALLS_LIGHTS is set */

static Depth3 g_depth;
static bool   g_depth_tried;

static Depth3 *depth_for(Renderer *r)
{
    SDL_GPUDevice *gpu = renderer_gpu(r);   /* NULL for a collecting renderer */
    if (gpu == NULL) return NULL;
    if (!g_depth_tried) {
        g_depth_tried = true;
        (void)depth3_init(&g_depth, gpu);   /* the engine's look: depth3_look_default */
    }
    return &g_depth;
}

void halls_gpu_shutdown(struct SDL_GPUDevice *gpu)
{
    (void)gpu;
    depth_demo_shutdown();   /* the proving grounds' meshes (off unless asked for) */
    lights_demo_shutdown();
    depth3_shutdown(&g_depth);
    g_depth_tried = false;
}

static void add_light(Depth3Scene *s, Vec3 pos, float radius, Color c)
{
    if (radius > 0.0f && s->light_count < DEPTH3_MAX_LIGHTS) s->lights[s->light_count++] = (Depth3Light){ pos, radius, c };
}

/* The level's own lights nearest the eye first, up to 'room' of them. */
static void nearest_lights(Depth3Scene *s, const Level *l, Vec3 eye, int room)
{
    bool used[LEVEL_MAX_LIGHTS] = { false };
    for (int n = 0; n < room; n++) {
        int best = -1;
        float best_d = 1e30f;
        for (int i = 0; i < l->light_count; i++) {
            const float d = vec3_length(vec3_sub(l->lights[i].pos, eye));
            if (!used[i] && d < best_d) {
                best = i;
                best_d = d;
            }
        }
        if (best < 0) return;
        used[best] = true;
        add_light(s, l->lights[best].pos, l->lights[best].radius, l->lights[best].color);
    }
}

static void fill_scene(Depth3Scene *s, const World *w, Vec3 eye, float yaw, float pitch, float time)
{
    SDL_memset(s, 0, sizeof *s);   /* sizeof *s: the struct it points to */
    s->eye = eye;
    s->yaw = yaw;
    s->pitch = pitch;
    s->fov_x = tune.fov_degrees * SDL_PI_F / 180.0f;
    s->near = tune.eye_near;
    s->time = time;
    /* A late afternoon over the courtyard: the light and air are this game's. */
    s->fog = (Color){ 0.46f, 0.52f, 0.62f, 1 };
    s->fog_density = tune.fog_density;
    s->sun_dir = vec3(0.45f, 0.72f, 0.40f);
    s->sun = (Color){ 1.25f, 1.08f, 0.88f, 1 };
    s->ambient = (Color){ 0.10f, 0.11f, 0.13f, 1 };
    s->sky_up = (Color){ 0.10f, 0.13f, 0.18f, 1 };
    s->sky = DEPTH3_SKY_ATMOSPHERE;
    s->sky_zenith = (Color){ 0.20f, 0.36f, 0.68f, 1 };
    s->planet_dir = vec3(-0.45f, 0.32f, 0.83f);
    s->planet_radius = 0.10f;
    s->planet_color = (Color){ 0.80f, 0.66f, 0.56f, 1 };
    s->shadow_map_size = tune.shadow_map_size;
    s->shadow_range = tune.shadow_range;
    s->shadow_far_range = tune.shadow_far_range;
    s->shadow_depth = tune.shadow_depth;
    s->shadow_normal_bias = tune.shadow_normal_bias;
    s->shadow_slope_bias = tune.shadow_slope_bias;
    s->shadow_strength = tune.shadow_strength;
    s->cloud_speed = tune.cloud_speed;
    s->cloud_cover = tune.cloud_cover;
    s->fog_falloff = tune.fog_falloff;
    s->sun_scatter = tune.sun_scatter;
    for (int i = 0; i < FLASH_MAX; i++) {
        const BlastFlash *f = &w->flashes[i];
        const float k = 1.0f - f->age / SDL_max(tune.blast_light_time, 0.01f);
        if (f->active && k > 0.0f) add_light(s, f->pos, f->radius * 3.0f, (Color){ 4.0f * k, 2.2f * k, 0.8f * k, 1 });
    }
    if (w->shot_age < tune.tracer_time) add_light(s, w->shot_from, 6.0f, (Color){ 0.8f, 1.6f, 2.0f, 1 });
}

void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    (void)art;
    (void)ui_tick;
    Depth3 *d = depth_for(r);
    if (d != NULL && depth3_begin(d, r)) {
        float yaw = world_yaw(w, alpha), pitch = world_pitch(w, alpha);
        const float time = w->time + alpha * GAME_TICK_DT;
        Vec3 eye = world_eye(w, alpha), right, up;
        depth_demo_view(&eye, &yaw, &pitch, (double)time);   /* the water demo's own eye; else nothing */
        depth3_camera_axes(yaw, pitch, NULL, &right, &up);
        /* The screen shake moves the eye a little along the view's right and up. */
        const Vec2 shake = shake_offset(&w->shake, tune.shake_max, w->shake_strength, w->time);
        eye = vec3_add(eye, vec3_add(vec3_scale(right, shake.x * 0.002f), vec3_scale(up, -shake.y * 0.002f)));
        Depth3Scene scene;
        fill_scene(&scene, w, eye, yaw, pitch, time);
        if (lights_demo_on()) lights_demo_scene(&scene);   /* by night */
        depth_demo_scene(&scene);   /* the water demo's weather; else nothing */
        scene_draw_sky(d, eye);
        Depth3Light lamps[SCENE_MAX_LAMPS];
        const int lamp_count = scene_draw_world(d, w, eye, alpha, lamps);
        depth3_end_casters(d);
        lights_demo_draw(d, time);   /* many lights and their markers (off unless asked for) */
        scene_draw_gun(d, w, eye, yaw, pitch);
        /* The lamp posts first (the courtyard's light), then the rooms' own, nearest first. */
        for (int i = 0; i < lamp_count; i++) {
            if (vec3_length(vec3_sub(lamps[i].pos, eye)) < 40.0f) add_light(&scene, lamps[i].pos, lamps[i].radius, lamps[i].color);
        }
        nearest_lights(&scene, &w->level, eye, DEPTH3_MAX_LIGHTS - scene.light_count);
        depth3_end(d, r, &scene);
    }
    hud_draw(w, r);
}