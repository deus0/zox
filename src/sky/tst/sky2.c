static entity sky2_test_cameras[2];
static entity sky2_test_skies[2];
static int sky2_test_stage;
static entity sky2_test_realm;
static byte* sky2_test_screens[5];     // the sky, restored, resized, at night, disabled
static int2 sky2_test_sizes[5];

// the screen read into slot: 1 once it is
static byte sky2_test_capture(int slot) {
    sky2_test_screens[slot] = zox_tst_screen(&sky2_test_sizes[slot]);
    return sky2_test_screens[slot] != NULL;
}

static void sky2_test_setup(void) {
#ifdef zox_tst_renderer_fixture
    zox_tst_renderer_setup();
#else
    zox_tst_world_setup();
#endif
    zox_disable_post_processing = 1;
}

static byte sky2_test_ready(ecs* world) {
    if (sky2_test_stage == 3 && did_dispose_resources) {
        opengl_restore_resources(world);
        return 0;
    }
    if (!zox_valid(main_app) || !global_mesh2.x) {
        zox_tst_waiting = "the app and fullscreen mesh";
        return 0;
    }
    if (!sky2_test_stage) {
        sky2_test_realm = zox_ins(world, prefab_realm);
        zox_setv(sky2_test_realm, ClockScale, 0);
        zox_setv(sky2_test_realm, ClockTime, (0.5 - sun_day_start) * sun_day_length);
        spawn_sun(world, sky2_test_realm, sun_color);
        for (int i = 0; i < 2; i++) {
            const entity camera = spawn_viewport_camera(world, main_app, float3_zero, quaternion_identity,
                90, viewport_grid_cell(i, 2, 1));
            zox_add(camera, CameraFilter);
            sky2_test_cameras[i] = camera;
            zox_link(world, camera, RealmLink, sky2_test_realm);
            const entity sky = spawn_skybox2(world, main_app, i == 1);
            zox_link(world, sky, CameraRenderer, camera);
            set_skybox_colors(world, sky, i ? color_rgb_green : color_rgb_red,
                i ? color_rgb_green : color_rgb_blue);
            sky2_test_skies[i] = sky;
        }
        sky2_test_stage++;
        return 0;
    }
    for (int i = 0; i < 2; i++) {
        if (!zox_getv(sky2_test_skies[i], MaterialGPULink) || zox_has(sky2_test_skies[i], SkyColorsDirty) ||
            zox_has(sky2_test_skies[i], SkyColorsUpdate)) {
            zox_tst_waiting = "both sky palettes to reach the GPU";
            return 0;
        }
    }
    if (sky2_test_stage == 1) {
        if (!sky2_test_capture(0)) {
            return 0;
        }
    } else if (sky2_test_stage == 2) {
        zox_setv(sky2_test_cameras[0], Position3D, ((float3) { 50, -70, 90 }));
        zox_setv(sky2_test_cameras[0], FieldOfView, 40);
        opengl_dispose_resources(world);
    } else if (sky2_test_stage == 3) {
        if (!sky2_test_capture(1)) {
            return 0;
        }
    } else if (sky2_test_stage == 4) {
        const int2 before = zox_getv(sky2_test_cameras[0], PixelSize);
        zox_setv(sky2_test_cameras[0], PixelSize, ((int2) { before.x, before.y / 2 }));
    } else if (sky2_test_stage == 5) {
        if (!sky2_test_capture(2)) {
            return 0;
        }
    } else if (sky2_test_stage == 6) {
        zox_setv(sky2_test_realm, ClockTime, (1 - sun_day_start) * sun_day_length);
    } else if (sky2_test_stage == 7) {
        if (!sky2_test_capture(3)) {
            return 0;
        }
    } else if (sky2_test_stage == 8) {
        noskybox = 1;
        if (!sky2_test_capture(4)) {
            return 0;
        }
    } else {
        return 1;
    }
    sky2_test_stage++;
    return 0;
}

static void sky2_test_check(ecs* world) {
    (void) world;
    byte* initial = sky2_test_screens[0];
    byte* restored = sky2_test_screens[1];
    byte* resized = sky2_test_screens[2];
    byte* night = sky2_test_screens[3];
    byte* disabled = sky2_test_screens[4];
    const int2 size = sky2_test_sizes[0], restored_size = sky2_test_sizes[1], resized_size = sky2_test_sizes[2];
    const int2 night_size = sky2_test_sizes[3], disabled_size = sky2_test_sizes[4];
    zox_tst_check(initial && restored && resized && night && disabled, "a Sky2 screen wasn't read");
    if (initial && restored && resized && night && disabled) {
        const byte* top = zox_tst_pixel(initial, size, size.x / 4, size.y / 8);
        const byte* bottom = zox_tst_pixel(initial, size, size.x / 4, size.y * 7 / 8);
        const byte* flat = zox_tst_pixel(initial, size, size.x * 3 / 4, size.y / 2);
        zox_tst_check(top[0] > top[2] && bottom[2] > bottom[0], "the Sky2 gradient did not run from blue to red");
        zox_tst_check(flat[1] > flat[0] + 50 && flat[1] > flat[2] + 50, "the second sky did not keep its green palette");
        zox_tst_check(int2_equals(size, restored_size) && !memcmp(initial, restored, (size_t) size.x * size.y * 3),
            "moving, zooming and restoring the camera changed its sky pixels");
        const byte* resized_top = zox_tst_pixel(resized, resized_size, size.x / 4, size.y * 9 / 16);
        const byte* resized_bottom = zox_tst_pixel(resized, resized_size, size.x / 4, size.y * 15 / 16);
        zox_tst_check(resized_top[0] > resized_top[2] && resized_bottom[2] > resized_bottom[0],
            "the gradient did not span the resized viewport");
        const byte* dark = zox_tst_pixel(night, night_size, night_size.x * 3 / 4, night_size.y / 2);
        zox_tst_check(dark[1] < flat[1] / 2, "realm midnight did not darken the daylight-enabled sky");
        const byte* same = zox_tst_pixel(night, night_size, night_size.x / 4, night_size.y * 9 / 16);
        zox_tst_check(zox_tst_pixel_difference(resized_top, same) <= 2, "midnight changed the unlit sky");
        const byte* off = zox_tst_pixel(disabled, disabled_size, disabled_size.x / 4, disabled_size.y / 8);
        zox_tst_check(zox_tst_pixel_difference(top, off) > 30, "the disabled sky was still visible");
    }
    static const char* names[5] = { "sky2", "restored", "resized", "night", "disabled" };
    for (int i = 0; i < 5; i++) {
        zox_tst_look(names[i], sky2_test_screens[i], sky2_test_sizes[i]);
        free(sky2_test_screens[i]);
    }
}

static void zox_tsts_sky2(void) {
    zox_tst_add("sky2_view", sky2_test_ready, sky2_test_check, 30);
    zox_tst_set_args("sky2_view", "--window 320x180");
    zox_tst_set_setup("sky2_view", sky2_test_setup, 1);
    zox_tst_set_app("sky2_view");
}
