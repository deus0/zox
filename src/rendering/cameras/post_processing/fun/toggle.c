void add_prefab_post_processing(ecs* world, entity e) {
    if (!e) {
        return;
    }
    zox_setv(e, CameraBlur, main_menu_blur);
    zox_setv(e, CameraVignette, main_menu_vignette);
    zox_setv(e, CameraTint, 0);
    zox_setv(e, CameraLids, 0);
    camera_set_grading(world, e, camera_grading_default, camera_exposure_default, camera_contrast_default,
        camera_saturation_default, camera_temperature_default);
    zox_setv(e, CameraPixelRows, camera_pixel_rows_default);
}

static void camera_set_post_processing(ecs* world, entity camera, byte enabled, byte effects, byte prefab) {
    if (!zox_valid(camera)) {
        return;
    }
    if (!enabled) {
        zox_remove(camera, RenderCamera);
        return;
    }
    const byte had_fbo = zox_has(camera, FrameBufferLink);
    const byte had_rbo = zox_has(camera, RenderBufferLink);
    const guint fbo = had_fbo ? zox_getv(camera, FrameBufferLink) : 0;
    const guint rbo = had_rbo ? zox_getv(camera, RenderBufferLink) : 0;
    if (!had_fbo) {
        zox_setv(camera, FrameBufferLink, 0);
    }
    if (!had_rbo) {
        zox_setv(camera, RenderBufferLink, 0);
    }
    if (effects && !zox_has(camera, CameraBlur)) {
        add_prefab_post_processing(world, camera);
    }
    zox_add(camera, RenderCamera);
    if (!prefab && (!fbo || !rbo)) {
        zox_add(camera, RenderCameraDirty);
    }
}

void apply_post_processing_setting(ecs* world, entity app, byte enabled) {
    zox_disable_post_processing = !enabled;
    if (zox_xr_active) {
        return;     // the eyes' own pass reads it (xr/fun/eye_post.c), no render textures
    }
    const entity prefabs[3] = { prefab_camera3, prefab_camera_game, prefab_camera_viewport };
    for (byte i = 0; i < 3; i++) {
        camera_set_post_processing(world, prefabs[i], enabled, i < 2, 1);
    }
    for (byte i = 0; i < max_cameras; i++) {
        camera_set_post_processing(world, main_cameras[i], enabled, 1, 0);
    }
    zox_each_begin(CameraViewport);
        camera_set_post_processing(world, e, enabled, 0, 0);
    zox_each_end();
    if (zox_valid(app)) {
        zox_add(app, WindowSizeDirty);
    }
}
