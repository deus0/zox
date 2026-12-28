// tst: grading_views and grading_views_alpha, a camera's grade reaches the pass that draws its view
//  (rendering/cameras/post_processing/fun/grading.c, zox_grade in res/shaders/view.glsl)
//  - the menu's camera in an empty void, its clear colour the whole view; the other effects off, so each pixel is the
//    clear colour through the grade alone
//  - each view changes one value from none, then reads what that value means: a stop doubles, no saturation is grey..
//  - the setting off draws as it was, the values still on the camera; on again it's graded again
//  - grading_views draws through the rgb pass, grading_views_alpha the rgba one: there a see through view stays so
//  - run: bash bsh/tst.sh grading_views, bash bsh/tst.sh grading_views_alpha
typedef struct {
    byte setting;
    float grading, exposure, contrast, saturation, temperature;
    color drawn;
    const char* file;       // its name, for the picture kept if the test fails
} zox_tst_grading_view;

#define zox_tst_grading_dim { 100, 70, 40, 255 }
#define zox_tst_grading_lit { 190, 170, 150, 255 }
#define zox_tst_grading_clear { 100, 70, 40, 0 }
const zox_tst_grading_view zox_tst_grading_views[] = {
    { 0, 1, 1, 1.5f, 0, 1, zox_tst_grading_dim, "off" },
    { 1, 1, 0, 1, 1, 0, zox_tst_grading_dim, "neutral" },
    { 1, 1, 1, 1, 1, 0, zox_tst_grading_dim, "exposure" },
    { 1, 0.5f, 1, 1, 1, 0, zox_tst_grading_dim, "half" },
    { 1, 0, 1, 1, 1, 0, zox_tst_grading_dim, "none" },
    { 1, 1, 0, 1, 0, 0, zox_tst_grading_dim, "grey" },
    { 1, 1, 0, 1, 1.5f, 0, zox_tst_grading_dim, "rich" },
    { 1, 1, 0, 1, 1, 1, zox_tst_grading_dim, "warm" },
    { 1, 1, 0, 1, 1, -1, zox_tst_grading_dim, "cool" },
    { 1, 1, 0, 1.5f, 1, 0, zox_tst_grading_dim, "contrast_dim" },
    { 1, 1, 0, 1.5f, 1, 0, zox_tst_grading_lit, "contrast_lit" },
    { 0, 1, 1, 1, 1, 0, zox_tst_grading_dim, "off_again" },
    { 1, 1, 1, 1, 1, 0, zox_tst_grading_dim, "on_again" },
    // the rgba pass alone
    { 0, 1, 1, 1, 1, 0, zox_tst_grading_clear, "clear_off" },
    { 1, 1, 1, 1, 1, 0, zox_tst_grading_clear, "clear_on" },
};
#define zox_tst_grading_views_all (int) (sizeof(zox_tst_grading_views) / sizeof(*zox_tst_grading_views))
#define zox_tst_grading_views_rgb (zox_tst_grading_views_all - 2)
static int zox_tst_grading_stage = 0;
static byte zox_tst_grading_set = 0;
static uint zox_tst_grading_passes = 0;
static byte* zox_tst_grading_images[zox_tst_grading_views_all];
static int2 zox_tst_grading_size;

static int zox_tst_grading_count() {
    return zox_game_render_texture_alpha ? zox_tst_grading_views_all : zox_tst_grading_views_rgb;
}

byte zox_tst_grading_views_ready(ecs* world) {
    const entity camera = main_cameras[0];
    if (!zox_valid(camera) || !zox_has(camera, CameraGrading)) {
        zox_tst_waiting = "the menu's camera";
        return 0;
    }
    const entity texture = zox_get_link(world, camera, RenderTextureLink);
    if (!zox_valid(texture) || !zox_getv(texture, TextureGPULink) || zox_has(texture, RenderTextureDirty)) {
        zox_tst_waiting = "the camera's render texture";
        return 0;
    }
    if (zox_tst_screen_fading(world)) {
        zox_tst_waiting = "the screen fader to fade out";
        return 0;
    }
    zox_tst_waiting = "the graded views";
    zox_tst_progress(zox_tst_grading_stage * 2 + zox_tst_grading_set);
    if (zox_tst_grading_stage >= zox_tst_grading_count()) {
        return 1;
    }
    const zox_tst_grading_view* view = &zox_tst_grading_views[zox_tst_grading_stage];
    if (!zox_tst_grading_set) {
        if (zox_tst_grading_stage == 0) {
            zox_tst_lids_make_void(world, camera);
            float3 eye = zox_getv(camera, Position3D);
            eye.y += 500;   // up in an empty sky
            zox_setv(camera, Position3D, eye);
            zox_set_tonemap(world, 0);
            zox_set_bloom(world, 0);
            zox_noise_strength = 0;
            if (zox_game_render_texture_alpha) {
                zox_add(texture, RenderTextureAlpha);   // its target keeps alpha, as a render frame's
                zox_add(texture, RenderTextureDirty);
            }
        }
        zox_tst_check(set_setting_byte(world, get_settings(world), "Colour Grading", view->setting), "no Colour Grading setting");
        zox_setv(camera, CameraGrading, view->grading);
        zox_setv(camera, CameraExposure, view->exposure);
        zox_setv(camera, CameraContrast, view->contrast);
        zox_setv(camera, CameraSaturation, view->saturation);
        zox_setv(camera, CameraTemperature, view->temperature);
        zox_setv(camera, Color, view->drawn);
        zox_tst_grading_passes = zox_tst_camera_render_passes;
        zox_tst_grading_set = 1;
        return 0;
    }
    if (zox_tst_camera_render_passes < zox_tst_grading_passes + 2) {
        return 0;
    }
    zox_tst_grading_images[zox_tst_grading_stage] = zox_tst_screen(&zox_tst_grading_size);
    if (!zox_tst_grading_images[zox_tst_grading_stage]) {
        return 0;
    }
    zox_tst_grading_stage++;
    zox_tst_grading_set = 0;
    return 0;
}

// a view's colour, clear of the menu
static int3 zox_tst_grading_read(int view) {
    const int2 size = zox_tst_grading_size;
    const byte* image = zox_tst_grading_images[view];
    zox_tst_check(image, "[%s] wasn't read", zox_tst_grading_views[view].file);
    if (!image) {
        return int3_zero;
    }
    const byte* p = zox_tst_pixel(image, size, size.x / 10, size.y * 9 / 10);
    const int3 c = { p[0], p[1], p[2] };
    return c;
}

static byte zox_tst_grading_is(int3 c, float r, float g, float b) {
    return fabsf(c.x - r) <= 3 && fabsf(c.y - g) <= 3 && fabsf(c.z - b) <= 3;
}

void zox_tst_grading_views_check(ecs* world) {
    (void) world;
    int3 c[zox_tst_grading_views_all] = { 0 };
    for (int i = 0; i < zox_tst_grading_count(); i++) {
        c[i] = zox_tst_grading_read(i);
        zox_log("[tst] grading [%s]: [%i %i %i]", zox_tst_grading_views[i].file, c[i].x, c[i].y, c[i].z);
    }
    zox_tst_check(zox_tst_grading_is(c[0], 100, 70, 40), "off, the view isn't as drawn");
    zox_tst_check(zox_tst_grading_is(c[1], 100, 70, 40), "a grade of nothing changed the view");
    zox_tst_check(zox_tst_grading_is(c[2], 200, 140, 80), "a stop of exposure isn't twice the light");
    zox_tst_check(zox_tst_grading_is(c[3], 150, 105, 60), "half a grade isn't half way to it");
    zox_tst_check(zox_tst_grading_is(c[4], 100, 70, 40), "none of a grade isn't as drawn");
    zox_tst_check(abs(c[5].x - c[5].y) <= 2 && abs(c[5].y - c[5].z) <= 2 && c[5].x > 40 && c[5].x < 100, "no saturation isn't a grey");
    zox_tst_check(c[6].x > c[0].x + 5 && c[6].z < c[0].z - 5, "more saturation isn't richer");
    zox_tst_check(c[7].x > c[0].x + 5 && c[7].z < c[0].z - 5, "warm isn't redder and less blue");
    zox_tst_check(c[8].x < c[0].x - 5 && c[8].z > c[0].z + 5, "cool isn't bluer and less red");
    zox_tst_check(c[9].x < 95 && c[9].y < 65 && c[9].z < 35, "contrast didn't darken what's under middle grey");
    zox_tst_check(c[10].x > 195 && c[10].y > 175 && c[10].z > 155, "contrast didn't brighten what's over middle grey");
    zox_tst_check(zox_tst_grading_is(c[11], 100, 70, 40), "turned off, the view isn't as drawn");
    zox_tst_check(zox_tst_grading_is(c[12], 200, 140, 80), "turned on again, the view isn't graded");
    if (zox_game_render_texture_alpha) {
        const int3 behind = c[13];
        zox_tst_check(!zox_tst_grading_is(behind, 100, 70, 40), "a see through view is drawn solid");
        zox_tst_check(zox_tst_grading_is(c[14], behind.x, behind.y, behind.z), "graded, a see through view isn't as see through");
    }
    for (int i = 0; i < zox_tst_grading_count(); i++) {
        zox_tst_look(zox_tst_grading_views[i].file, zox_tst_grading_images[i], zox_tst_grading_size);
        free(zox_tst_grading_images[i]);
    }
}

static void zox_tst_grading_alpha_setup() {
    zox_tst_post_screen_setup();
    zox_game_render_texture_alpha = 1;
}

void zox_tsts_grading_views() {
#ifndef zox_module_universe
    // the full app: its settings and the menu's screen
    zox_tst_add("grading_views", zox_tst_grading_views_ready, zox_tst_grading_views_check, 30);
    zox_tst_set_args("grading_views", "--window 64x64");
    zox_tst_set_setup("grading_views", zox_tst_post_screen_setup, 1);
    zox_tst_set_full("grading_views");
    zox_tst_set_manual("grading_views");
    zox_tst_add("grading_views_alpha", zox_tst_grading_views_ready, zox_tst_grading_views_check, 30);
    zox_tst_set_args("grading_views_alpha", "--window 64x64");
    zox_tst_set_setup("grading_views_alpha", zox_tst_grading_alpha_setup, 1);
    zox_tst_set_full("grading_views_alpha");
    zox_tst_set_manual("grading_views_alpha");
#endif
}
