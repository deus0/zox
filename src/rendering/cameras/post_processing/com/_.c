// a camera's effects, its pass' uniforms (fun/pass.c), set on the camera3 prefab (pre/_.c)
zoxc_float(CameraBlur);
zoxc_float(CameraVignette);
zoxc_float(CameraNoise);    // how much of the grain (setting "Noise") shows, all of it without one
zoxc_float(CameraTint);     // under water: the view tinted deep blue, 0 to 1 (eased, src/terrains/voxel/sys/water_view.c)
zoxc_float(CameraLids);     // the eyes closing, 0 open to 1 shut: lids from the top and bottom (render_texture frag, xr eye_render.c)
// colour grading (fun/grading.c), after the bloom and before the tonemap; as drawn at 0, 1 or 0 stops
zoxc_float(CameraGrading);      // how much of its grade shows, 0 none to 1 all of it
zoxc_float(CameraExposure);     // in stops: each doubles the light, under 0 halves it
zoxc_float(CameraContrast);     // 1 as drawn, over it darks go darker and brights brighter, 0 all middle grey
zoxc_float(CameraSaturation);   // 1 as drawn, 0 grey
zoxc_float(CameraTemperature);  // 0 as drawn, to 1 warm (orange), to -1 cool (blue)
zox_tag(CameraGraded);          // its grade is drawn: the Colour Grading setting's on
// pixelation (fun/pixelation.c)
zoxc_int(CameraPixelRows);      // how many big pixels high its view is drawn, 0 as it is
zox_tag(CameraPixelated);       // drawn so: the Pixelation setting's on
// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingPostProcessing);
zox_tag(SettingCameraOutlines);
zox_tag(SettingTonemap);
zox_tag(SettingBloom);
zox_tag(SettingNoise);
zox_tag(SettingHdr);
zox_tag(SettingVignette);
zox_tag(SettingColorGrading);
zox_tag(SettingPixelation);

void zox_components_post_processing(ecs* world) {
    zoxd_float(CameraBlur);
    zoxd_float(CameraVignette);
    zoxd_float(CameraNoise);
    zoxd_float(CameraTint);
    zoxd_float(CameraLids);
    zoxd_float(CameraGrading);
    zoxd_float(CameraExposure);
    zoxd_float(CameraContrast);
    zoxd_float(CameraSaturation);
    zoxd_float(CameraTemperature);
    zoxd_tag(CameraGraded);
    zoxd_int(CameraPixelRows);
    zoxd_tag(CameraPixelated);
    zoxd_tag(SettingPostProcessing);
    zoxd_tag(SettingCameraOutlines);
    zoxd_tag(SettingTonemap);
    zoxd_tag(SettingBloom);
    zoxd_tag(SettingNoise);
    zoxd_tag(SettingHdr);
    zoxd_tag(SettingVignette);
    zoxd_tag(SettingColorGrading);
    zoxd_tag(SettingPixelation);
}
