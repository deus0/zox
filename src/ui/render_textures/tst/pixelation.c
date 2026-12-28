// tst: pixelation_views and pixelation_views_alpha, a camera's view in big pixels through the pass that draws it
//  (rendering/cameras/post_processing/fun/pixelation.c, zox_pixel_at in res/shaders/view.glsl)
//  - the menu's camera up in an empty void, a turned cube in front: its slanted edges cross the view under the title
//  - a view 64 high in 8 rows is squares of 8 pixels, in 16 of 4: each square one colour all through, whatever else is
//    drawn (the grain, bloom, a grade); off, or with no rows, the edges cross them
//  - with Colour Grading: either alone, and both
//  - pixelation_views draws through the rgb pass, pixelation_views_alpha the rgba one: there what's see through stays so
//  - run: bash bsh/tst.sh pixelation_views, bash bsh/tst.sh pixelation_views_alpha
typedef struct {
    byte pixelation, grading, bloom;
    int rows;
    float noise;
    const char* file;       // its name, for the picture kept if the test fails
} zox_tst_pixel_view;

const zox_tst_pixel_view zox_tst_pixel_views[] = {
    { 0, 0, 0, 8, 0, "off" },
    { 1, 0, 0, 8, 0, "rows_8" },
    { 1, 0, 0, 16, 0, "rows_16" },
    { 1, 0, 0, 0, 0, "rows_0" },
    { 1, 0, 0, 8, 0.5f, "noise" },
    { 0, 0, 1, 8, 0, "bloom_off" },
    { 1, 0, 1, 8, 0, "bloom" },
    { 0, 1, 0, 8, 0, "graded" },
    { 1, 1, 0, 8, 0, "both" },
    { 0, 0, 0, 8, 0, "off_again" },
};
#define zox_tst_pixel_views_count (int) (sizeof(zox_tst_pixel_views) / sizeof(*zox_tst_pixel_views))
static byte* zox_tst_pixel_images[(int) (sizeof(zox_tst_pixel_views) / sizeof(*zox_tst_pixel_views))];
static int2 zox_tst_pixel_size;
static int zox_tst_pixel_stage = 0;
static byte zox_tst_pixel_set = 0;

byte zox_tst_pixelation_views_ready(ecs* world) {
    const entity camera = main_cameras[0];
    if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady) || !zox_valid(camera) || !zox_has(camera, CameraPixelRows)) {
        zox_tst_waiting = "the menu's camera";
        return 0;
    }
    const entity texture = zox_get_link(world, camera, RenderTextureLink);
    if (!zox_valid(texture) || !zox_getv(texture, TextureGPULink)) {
        zox_tst_waiting = "the camera's render texture";
        return 0;
    }
    if (!zox_tst_hdr_cube) {
        zox_tst_lids_make_void(world, camera);
        zox_setv(camera, Color, ((color) { 40, 70, 100, zox_game_render_texture_alpha ? 0 : 255 }));
        float3 eye = zox_getv(camera, Position3D);
        eye.y += 500;
        zox_setv(camera, Position3D, eye);
        zox_tst_hdr_cube = spawn_cube(world, prefab_cube, move_along_direction(eye, zox_getv(camera, Rotation3D), -1), 0.5f);
        zox_setv(zox_tst_hdr_cube, Color, ((color) { 200, 160, 120, 255 }));
        zox_setv(zox_tst_hdr_cube, Rotation3D, quaternion_from_euler((float3) { 0.5f, 0.4f, 0.35f }));
        if (zox_game_render_texture_alpha) {
            zox_add(texture, RenderTextureAlpha);
            zox_add(texture, RenderTextureDirty);
        }
        zox_set_tonemap(world, 0);
        camera_set_grading(world, camera, 1, -1, 1, 1, 0);   // half the light
    }
    if (zox_tst_screen_fading(world)) {
        zox_tst_waiting = "the screen fader to fade out";
        return 0;
    }
    zox_tst_waiting = "the cube's views";
    zox_tst_progress(zox_tst_pixel_stage * 2 + zox_tst_pixel_set);
    if (zox_tst_pixel_stage >= zox_tst_pixel_views_count) {
        return 1;
    }
    const zox_tst_pixel_view* view = &zox_tst_pixel_views[zox_tst_pixel_stage];
    if (!zox_tst_pixel_set) {
        zox_tst_check(set_setting_byte(world, get_settings(world), "Pixelation", view->pixelation), "no Pixelation setting");
        zox_tst_check(set_setting_byte(world, get_settings(world), "Colour Grading", view->grading), "no Colour Grading setting");
        zox_set_bloom(world, view->bloom);
        zox_setv(zox_tst_hdr_cube, Brightness, view->bloom ? 2 : 1);
        zox_noise_strength = view->noise;
        zox_setv(camera, CameraPixelRows, view->rows);
        zox_tst_hdr_passes = zox_tst_camera_render_passes;
        zox_tst_pixel_set = 1;
        return 0;
    }
    if (!zox_tst_hdr_drawn(world, camera)) {
        return 0;
    }
    zox_tst_pixel_images[zox_tst_pixel_stage] = zox_tst_screen(&zox_tst_pixel_size);
    if (!zox_tst_pixel_images[zox_tst_pixel_stage]) {
        return 0;
    }
    zox_tst_pixel_stage++;
    zox_tst_pixel_set = 0;
    return 0;
}

// how many squares this size under the title have more than one colour
static int zox_tst_pixel_mixed(const byte* image, int2 size, int square) {
    int mixed = 0;
    for (int y = 40; y < size.y; y += square) for (int x = 0; x < size.x; x += square) {
        const byte* first = zox_tst_pixel(image, size, x, y);
        byte same = 1;
        for (int j = 0; j < square; j++) for (int i = 0; i < square; i++) {
            const byte* p = zox_tst_pixel(image, size, x + i, y + j);
            same &= abs(p[0] - first[0]) <= 1 && abs(p[1] - first[1]) <= 1 && abs(p[2] - first[2]) <= 1;
        }
        mixed += !same;
    }
    return mixed;
}

// the mean light under the title, 0 to 255
static float zox_tst_pixel_mean(const byte* image, int2 size) {
    uint sum = 0, count = 0;
    for (int y = 40; y < size.y; y++) for (int x = 0; x < size.x; x++) {
        const byte* p = zox_tst_pixel(image, size, x, y);
        sum += p[0] + p[1] + p[2];
        count += 3;
    }
    return sum / (float) count;
}

// the views kept if it failed (as pngs, to look at), then freed
static void zox_tst_pixel_release(void) {
    for (int i = 0; i < zox_tst_pixel_views_count; i++) {
        zox_tst_look(zox_tst_pixel_views[i].file, zox_tst_pixel_images[i], zox_tst_pixel_size);
        free(zox_tst_pixel_images[i]);
        zox_tst_pixel_images[i] = NULL;
    }
}

void zox_tst_pixelation_views_check(ecs* world) {
    (void) world;
    int eights[zox_tst_pixel_views_count] = { 0 }, fours[zox_tst_pixel_views_count] = { 0 };
    float mean[zox_tst_pixel_views_count] = { 0 };
    int3 corner[zox_tst_pixel_views_count] = { 0 };
    for (int i = 0; i < zox_tst_pixel_views_count; i++) {
        const int2 size = zox_tst_pixel_size;
        const byte* image = zox_tst_pixel_images[i];
        zox_tst_check(image && size.x == 64 && size.y == 64, "[%s] wasn't read 64 wide and high", zox_tst_pixel_views[i].file);
        if (!image || size.x != 64 || size.y != 64) {
            zox_tst_pixel_release();
            return;
        }
        eights[i] = zox_tst_pixel_mixed(image, size, 8);
        fours[i] = zox_tst_pixel_mixed(image, size, 4);
        mean[i] = zox_tst_pixel_mean(image, size);
        const byte* p = zox_tst_pixel(image, size, 2, 61);
        corner[i] = (int3) { p[0], p[1], p[2] };
        zox_log("[tst] pixelation [%s]: squares of 8 mixed [%i], of 4 [%i], mean [%.1f], corner [%i %i %i]",
            zox_tst_pixel_views[i].file, eights[i], fours[i], mean[i], corner[i].x, corner[i].y, corner[i].z);
    }
    zox_tst_check(eights[0] > 0 && fours[0] > 0, "off, no edge crosses the squares, nothing to see");
    zox_tst_check(eights[1] == 0, "8 rows, [%i] squares of 8 pixels aren't one colour", eights[1]);
    zox_tst_check(fours[2] == 0, "16 rows, [%i] squares of 4 pixels aren't one colour", fours[2]);
    zox_tst_check(eights[2] > 0, "16 rows are as big as 8");
    zox_tst_check(eights[3] == eights[0] && fours[3] == fours[0], "no rows isn't as drawn");
    zox_tst_check(eights[4] == 0, "with the grain, [%i] squares aren't one colour", eights[4]);
    zox_tst_check(eights[5] > 0, "off with bloom, no edge crosses the squares");
    zox_tst_check(eights[6] == 0, "with bloom, [%i] squares aren't one colour", eights[6]);
    zox_tst_check(fabsf(mean[1] - mean[0]) < 4, "pixelated, the view's light went from [%.1f] to [%.1f]", mean[0], mean[1]);
    zox_tst_check(eights[7] > 0 && mean[7] < mean[0] * 0.8f, "graded alone, it's pixelated or not graded");
    zox_tst_check(eights[8] == 0 && mean[8] < mean[1] * 0.8f, "both, it isn't pixelated or not graded");
    zox_tst_check(eights[9] == eights[0] && fours[9] == fours[0], "turned off, it isn't as drawn");
    if (zox_game_render_texture_alpha) {
        zox_tst_check(abs(corner[0].z - 100) > 5, "the see through background is drawn solid");
        zox_tst_check(abs(corner[1].x - corner[0].x) <= 1 && abs(corner[1].y - corner[0].y) <= 1 && abs(corner[1].z - corner[0].z) <= 1,
            "pixelated, a see through background isn't as see through");
    }
    zox_tst_pixel_release();
}

// effects_saved: Colour Grading and Pixelation as the player saved them, over what the game starts with
//  - a settings file with the other of each than the game's, loaded as it boots: the settings, the camera and the values are
//    the file's. The camera's given a grade and big pixels here, as a game would. Any game: zox_tst_game=zeland bash bsh/tst.sh effects_saved. What each starts with is logged
static byte zox_tst_effects_start[2];
static byte zox_tst_effects_written = 0;

static void zox_tst_effects_saved_setup() {
    zox_tst_effects_start[0] = zox_color_grading;
    zox_tst_effects_start[1] = zox_pixelation;
    snprintf(zox_saves_root, sizeof(zox_saves_root), "%s", zox_tst_path("effects_saved"));
    zox_mkdirs(zox_saves_root);
    FILE* file = fopen(get_settings_file(game_name), "w");
    if (file) {
        fprintf(file, "Colour Grading:byte:%i\nPixelation:byte:%i\n", !zox_color_grading, !zox_pixelation);
        fclose(file);
        zox_tst_effects_written = 1;
    }
}

static byte zox_tst_effects_saved_ready(ecs* world) {
    zox_tst_waiting = "the saved settings to load and the menu's camera";
    static int frames = 0;
    if (!get_settings(world) || zox_getv(get_settings(world), LoadSettings) != zox_load_settings_end || !zox_valid(main_cameras[0])) {
        return 0;
    }
    const entity camera = main_cameras[0];
    if (!zox_has(camera, CameraGrading) || !zox_has(camera, CameraPixelRows)) {
        camera_set_grading(world, camera, 1, 0, 1, 1, 0);
        zox_setv(camera, CameraPixelRows, 8);
        return 0;
    }
    return ++frames > 5;
}

static void zox_tst_effects_saved_check(ecs* world) {
    const entity grading = find_setting(world, zox_id(SettingColorGrading));
    const entity pixelation = find_setting(world, zox_id(SettingPixelation));
    const byte want[2] = { !zox_tst_effects_start[0], !zox_tst_effects_start[1] };
    zox_log("[tst] [%s] starts with Colour Grading [%i] Pixelation [%i], saved [%i %i]", game_name, zox_tst_effects_start[0],
        zox_tst_effects_start[1], want[0], want[1]);
    zox_tst_check(zox_tst_effects_written, "couldn't write the settings file");
    zox_tst_check(zox_getv(grading, SettingByte) == want[0] && zox_getv(pixelation, SettingByte) == want[1],
        "the settings are [%i %i], not the saved", zox_getv(grading, SettingByte), zox_getv(pixelation, SettingByte));
    zox_tst_check(zox_color_grading == want[0] && zox_pixelation == want[1], "the effects are [%i %i], not the saved",
        zox_color_grading, zox_pixelation);
    const entity camera = main_cameras[0];
    zox_tst_check(zox_has(camera, CameraGraded) == want[0] && zox_has(camera, CameraPixelated) == want[1],
        "the camera has [%i %i], not the saved", zox_has(camera, CameraGraded), zox_has(camera, CameraPixelated));
}

void zox_tsts_pixelation_views() {
#ifndef zox_module_universe
    zox_tst_add("pixelation_views", zox_tst_pixelation_views_ready, zox_tst_pixelation_views_check, 30);
    zox_tst_set_args("pixelation_views", "--window 64x64 --nooutlines");
    zox_tst_set_setup("pixelation_views", zox_tst_post_screen_setup, 1);
    zox_tst_set_full("pixelation_views");
    zox_tst_set_manual("pixelation_views");
    zox_tst_add("pixelation_views_alpha", zox_tst_pixelation_views_ready, zox_tst_pixelation_views_check, 30);
    zox_tst_set_args("pixelation_views_alpha", "--window 64x64 --nooutlines");
    zox_tst_set_setup("pixelation_views_alpha", zox_tst_grading_alpha_setup, 1);
    zox_tst_set_full("pixelation_views_alpha");
    zox_tst_set_manual("pixelation_views_alpha");
    zox_tst_add("effects_saved", zox_tst_effects_saved_ready, zox_tst_effects_saved_check, 30);
    zox_tst_set_setup("effects_saved", zox_tst_effects_saved_setup, 1);
    zox_tst_set_full("effects_saved");
    zox_tst_set_manual("effects_saved");
#endif
}
