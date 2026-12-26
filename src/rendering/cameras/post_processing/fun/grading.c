// colour grading: a render camera's own look, its values (com/_.c) read by its pass as it draws
//  - the Colour Grading setting (zox_set_color_grading) puts CameraGraded on the cameras with values, or takes it off:
//    their values stay, so each comes back as its game set it. A camera spawned after takes it as it's given its values
//    (camera_grading_event, eve/_.c)
//  - the maths: zox_grade, res/shaders/view.glsl

// a camera given its own grade: a game's camera, or a prefab for all spawned from it
void camera_set_grading(ecs* world, entity camera, float grading, float exposure, float contrast, float saturation,
    float temperature)
{
    zox_setv(camera, CameraGrading, grading);
    zox_setv(camera, CameraExposure, exposure);
    zox_setv(camera, CameraContrast, contrast);
    zox_setv(camera, CameraSaturation, saturation);
    zox_setv(camera, CameraTemperature, temperature);
}

// the setting, on every camera there with a grade
void zox_set_color_grading(ecs* world, byte enabled) {
    zox_color_grading = enabled;
    cameras_set_effect(world, zox_id(CameraGrading), zox_id(CameraGraded), enabled);
}

// a pass' grading uniforms (its material bound), off without a camera or its grade
void render_texture_grading(ecs* world, entity camera, guint material) {
    const gint grading = zox_gpu_get_material_property(material, "grading");
    if (grading < 0) {
        return;
    }
    const byte graded = zox_valid(camera) && zox_has(camera, CameraGraded) && zox_has(camera, CameraGrading);
    const float amount = graded ? clampf(zox_getv(camera, CameraGrading), 0, 1) : 0;
    zox_gpu_float(grading, amount);
    if (amount <= 0) {
        return;     // the pass skips it, the rest unread
    }
    zox_gpu_float(zox_gpu_get_material_property(material, "exposure"),
        zox_has(camera, CameraExposure) ? zox_getv(camera, CameraExposure) : 0);
    zox_gpu_float(zox_gpu_get_material_property(material, "contrast"),
        zox_has(camera, CameraContrast) ? zox_getv(camera, CameraContrast) : 1);
    zox_gpu_float(zox_gpu_get_material_property(material, "saturation"),
        zox_has(camera, CameraSaturation) ? zox_getv(camera, CameraSaturation) : 1);
    zox_gpu_float(zox_gpu_get_material_property(material, "temperature"),
        zox_has(camera, CameraTemperature) ? clampf(zox_getv(camera, CameraTemperature), -1, 1) : 0);
}
