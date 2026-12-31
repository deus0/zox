// tst: grading_setting, the Colour Grading setting puts its tag on cameras with a grade and takes it off
//  - the settings (a bare entity with post processing's in a module build), a camera with its own values, whole in
//    one frame
//  - on: that camera, one spawned after and one given its grade after are graded; off: none are, their values kept
//  - a camera spawning in the same merge as the setting changes is graded (a launch with --grading: it wasn't)
//  - a camera without a grade is left alone; one given post processing as the game runs has a grade too
//  - run: bash bsh/tst.sh grading_setting
static byte zox_tst_grading_setting_ready(ecs* world) {
    zox_tst_waiting = "the settings";
    return zox_valid(prefab_camera3) &&
        (!get_settings(world) || find_setting(world, zox_id(SettingColorGrading)));
}

// a camera with a grade and rows of its own: the prefab has none unless a game turned post processing on before it was made
static entity zox_tst_grading_camera(ecs* world) {
    zox_instance(prefab_camera3);
    if (!zox_has(e, CameraGrading)) {
        add_prefab_post_processing(world, e);
    }
    return e;
}

static void zox_tst_grading_set(ecs* world, entity setting, byte value) {
    zox_setv(setting, SettingByte, value);
    zox_add(setting, Dirty);
}

static byte zox_tst_grading_kept(ecs* world, entity camera) {
    return zox_getv(camera, CameraGrading) == 0.5f && zox_getv(camera, CameraExposure) == 0.75f &&
        zox_getv(camera, CameraContrast) == 1.2f && zox_getv(camera, CameraSaturation) == 0.6f &&
        zox_getv(camera, CameraTemperature) == -0.4f;
}

static void zox_tst_grading_setting_check(ecs* world) {
    const byte was = zox_color_grading;
    const byte bare = !get_settings(world);
    const entity settings = bare ? zox_new() : get_settings(world);
    if (bare) {
        post_processing_settings_spawn(world, settings);
    }
    zox_set_color_grading(world, 0);
    const entity setting = zox_get_child_by_id(world, settings, zox_id(SettingColorGrading));
    zox_tst_check(zox_valid(setting), "there's no Colour Grading setting");
    if (!zox_valid(setting)) {
        return;
    }
    zox_tst_check(zox_get_link(world, setting, SettingGroupLink) == zox_get_child_by_id(world, settings, zox_id(SettingPostProcessing)),
        "Colour Grading isn't under Post Processing");
    const entity first = zox_tst_grading_camera(world);
    camera_set_grading(world, first, 0.5f, 0.75f, 1.2f, 0.6f, -0.4f);
    const entity plain = zox_new();     // no grade
    zox_add(plain, Camera3);
    zox_tst_check(!zox_has(first, CameraGraded), "off, a camera is graded");

    zox_tst_grading_set(world, setting, 1);
    const entity second = zox_tst_grading_camera(world);
    const entity given = zox_new();
    camera_set_grading(world, given, 1, 0, 1, 1, 0);
    zox_tst_check(zox_color_grading == 1, "on, the setting's value is [%i]", zox_color_grading);
    zox_tst_check(zox_has(first, CameraGraded), "on, the camera there already isn't graded");
    zox_tst_check(zox_has(second, CameraGraded), "on, a camera spawned after isn't graded");
    zox_tst_check(zox_has(given, CameraGraded), "on, a camera given its grade after isn't graded");
    zox_tst_check(!zox_has(plain, CameraGraded) && !zox_has(plain, CameraGrading), "on, a camera without a grade was given one");
    zox_tst_check(zox_tst_grading_kept(world, first), "on, the camera's own values changed");
    zox_tst_check(zox_has(second, CameraGrading) && zox_has(second, CameraExposure) && zox_has(second, CameraContrast) &&
        zox_has(second, CameraSaturation) && zox_has(second, CameraTemperature), "a spawned camera hasn't all of a grade");

    zox_remove(setting, Dirty);
    zox_tst_grading_set(world, setting, 0);
    const entity third = zox_tst_grading_camera(world);
    zox_tst_check(!zox_has(first, CameraGraded) && !zox_has(second, CameraGraded) && !zox_has(given, CameraGraded),
        "off, a camera is still graded [%i %i %i]", zox_has(first, CameraGraded), zox_has(second, CameraGraded),
        zox_has(given, CameraGraded));
    zox_tst_check(!zox_has(third, CameraGraded), "off, a camera spawned after is graded");
    zox_tst_check(zox_tst_grading_kept(world, first), "off, the camera's own values weren't kept");

    zox_remove(setting, Dirty);
    zox_tst_grading_set(world, setting, 1);
    camera_set_post_processing(world, plain, 1, 1, 0);  // Post Processing turned on as it runs (--nopost)
    zox_tst_check(zox_has(first, CameraGraded) && zox_tst_grading_kept(world, first), "on again, the camera's grade isn't back");
    zox_tst_check(zox_has(plain, CameraGrading) && zox_has(plain, CameraGraded), "given post processing, a camera has no grade");

    // a camera spawning in the merge the setting changes in, as a game's first does at launch
    zox_set_color_grading(world, 0);
    zox_defer_begin();
    const entity merged = zox_tst_grading_camera(world);
    zox_set_color_grading(world, 1);
    zox_defer_end();
    zox_tst_check(zox_has(merged, CameraGraded), "turned on in the merge a camera spawns in, it isn't graded");

    const entity spawned[6] = { first, second, third, given, plain, merged };
    for (byte i = 0; i < 6; i++) {
        zox_delete(spawned[i]);
    }
    if (bare) {
        zox_delete(settings);
    }
    zox_set_color_grading(world, was);
}

void zox_tsts_grading_setting(ecs* world) {
    (void) world;
    zox_tst_add("grading_setting", zox_tst_grading_setting_ready, zox_tst_grading_setting_check, 10);
    zox_tst_set_setup("grading_setting", NULL, 1);
    zox_tst_set_manual("grading_setting");
}
