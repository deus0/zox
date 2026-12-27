// tst: pixelation_setting, the Pixelation setting puts its tag on cameras with rows and takes it off, alone
//  - the settings (a bare entity with post processing's in a module build), whole in one frame
//  - on: a camera there, one spawned after and one spawning in the same merge are pixelated; off: none are, their rows kept
//  - neither it nor Colour Grading changes the other's cameras; one without rows is left alone
//  - pixelation_cells: whole pixels each, as many rows at any size, none when they'd be a pixel or less
//  - run: bash bsh/tst.sh pixelation_setting
static byte zox_tst_pixelation_setting_ready(ecs* world) {
    zox_tst_waiting = "the settings";
    return zox_valid(prefab_camera3) &&
        (!get_settings(world) || find_setting(world, zox_id(SettingPixelation)));
}

static void zox_tst_pixelation_cells() {
    const int2 sizes[4] = { { 1920, 1080 }, { 3840, 2160 }, { 960, 540 }, { 1920, 540 } };
    for (byte i = 0; i < 4; i++) {
        const float2 cells = pixelation_cells(sizes[i], 135);
        const float pixel = sizes[i].y / cells.y;
        zox_tst_check(cells.y == 135, "[%i] high is [%f] rows, not [135]", sizes[i].y, cells.y);
        zox_tst_check(fabsf(sizes[i].x / cells.x - pixel) < 0.001f, "[%i %i]'s pixels aren't square", sizes[i].x, sizes[i].y);
    }
    const float uneven = 1000 / pixelation_cells((int2) { 1000, 1000 }, 270).y;
    zox_tst_check(fabsf(uneven - 4) < 0.001f, "a size that doesn't divide has pixels of [%f], not whole", uneven);
    zox_tst_check(pixelation_cells((int2) { 1920, 1080 }, 0).x == 0, "no rows is pixelated");
    zox_tst_check(pixelation_cells((int2) { 320, 200 }, 270).x == 0, "more rows than the view has is pixelated");
    zox_tst_check(pixelation_cells(int2_zero, 270).x == 0, "a view of no size is pixelated");
}

static void zox_tst_pixelation_setting_check(ecs* world) {
    zox_tst_pixelation_cells();
    const byte was = zox_pixelation, was_grading = zox_color_grading;
    const byte bare = !get_settings(world);
    const entity settings = bare ? zox_new() : get_settings(world);
    if (bare) {
        post_processing_settings_spawn(world, settings);
    }
    zox_set_pixelation(world, 0);
    zox_set_color_grading(world, 0);
    const entity setting = zox_get_child_by_id(world, settings, zox_id(SettingPixelation));
    const entity grading = zox_get_child_by_id(world, settings, zox_id(SettingColorGrading));
    zox_tst_check(zox_valid(setting) && zox_valid(grading), "there's no Pixelation or Colour Grading setting");
    if (!zox_valid(setting) || !zox_valid(grading)) {
        return;
    }
    zox_tst_check(zox_get_link(world, setting, SettingGroupLink) == zox_get_child_by_id(world, settings, zox_id(SettingPostProcessing)),
        "Pixelation isn't under Post Processing");
    const entity first = zox_tst_grading_camera(world);
    zox_setv(first, CameraPixelRows, 100);
    const entity plain = zox_new();     // no rows
    zox_add(plain, Camera3);
    zox_tst_check(!zox_has(first, CameraPixelated), "off, a camera is pixelated");

    zox_tst_grading_set(world, setting, 1);
    const entity second = zox_tst_grading_camera(world);
    zox_tst_check(zox_pixelation == 1, "on, the setting's value is [%i]", zox_pixelation);
    zox_tst_check(zox_has(first, CameraPixelated) && zox_has(second, CameraPixelated), "on, a camera isn't pixelated [%i %i]",
        zox_has(first, CameraPixelated), zox_has(second, CameraPixelated));
    zox_tst_check(!zox_has(plain, CameraPixelated), "on, a camera without rows is pixelated");
    zox_tst_check(!zox_has(first, CameraGraded) && !zox_color_grading, "it turned Colour Grading on");
    zox_tst_check(zox_getv(first, CameraPixelRows) == 100, "on, the camera's own rows changed");

    zox_tst_grading_set(world, grading, 1);
    zox_tst_check(zox_has(first, CameraPixelated) && zox_has(first, CameraGraded), "both on, a camera hasn't both");
    zox_remove(setting, Dirty);
    zox_tst_grading_set(world, setting, 0);
    const entity third = zox_tst_grading_camera(world);
    zox_tst_check(!zox_has(first, CameraPixelated) && !zox_has(second, CameraPixelated) && !zox_has(third, CameraPixelated),
        "off, a camera is still pixelated");
    zox_tst_check(zox_has(first, CameraGraded) && zox_color_grading == 1, "it turned Colour Grading off");
    zox_tst_check(zox_getv(first, CameraPixelRows) == 100, "off, the camera's own rows changed");

    zox_defer_begin();
    const entity merged = zox_tst_grading_camera(world);
    zox_set_pixelation(world, 1);
    zox_defer_end();
    zox_tst_check(zox_has(merged, CameraPixelated), "turned on in the merge a camera spawns in, it isn't pixelated");

    const entity spawned[5] = { first, second, third, plain, merged };
    for (byte i = 0; i < 5; i++) {
        zox_delete(spawned[i]);
    }
    if (bare) {
        zox_delete(settings);
    }
    zox_set_pixelation(world, was);
    zox_set_color_grading(world, was_grading);
}

void zox_tsts_pixelation_setting(ecs* world) {
    (void) world;
    zox_tst_add("pixelation_setting", zox_tst_pixelation_setting_ready, zox_tst_pixelation_setting_check, 10);
    zox_tst_set_setup("pixelation_setting", NULL, 1);
    zox_tst_set_manual("pixelation_setting");
}
