// pixelation: a render camera's view drawn in big square pixels, its pass reading its size (com/_.c) as it draws
//  - CameraPixelRows is how many of them high the view is, so it looks the same at any window size, downscale or split
//    screen; each is a whole number of its texture's pixels, or their sizes would differ across the view
//  - the 3D view's drawn as ever, its lights, depth and outlines whole: only its picture is made of bigger pixels
//  - the Pixelation setting (zox_set_pixelation) puts CameraPixelated on the cameras with rows, or takes it off. A
//    camera spawned after takes it as it's given them (camera_pixelation_event, eve/_.c)
//  - the shader: zox_pixel_at, res/shaders/view.glsl

// the setting, on every camera there with a size for its pixels
void zox_set_pixelation(ecs* world, byte enabled) {
    zox_pixelation = enabled;
    cameras_set_effect(world, zox_id(CameraPixelRows), zox_id(CameraPixelated), enabled);
}

// how many big pixels a view of this size is across and up, so many rows wanted: 0 none, it's drawn as it is
float2 pixelation_cells(int2 size, int rows) {
    if (rows <= 0 || size.x <= 0 || size.y <= 0) {
        return float2_zero;
    }
    const float pixel = roundf(size.y / (float) rows);
    return pixel <= 1 ? float2_zero : (float2) { size.x / pixel, size.y / pixel };
}

// a pass' pixelation uniform (its material bound), off without a camera or its rows
void render_texture_pixelation(ecs* world, entity render_texture, entity camera, guint material) {
    const gint cells = zox_gpu_get_material_property(material, "pixel_cells");
    if (cells < 0) {
        return;
    }
    const byte pixelated = zox_valid(camera) && zox_has(camera, CameraPixelated) && zox_has(camera, CameraPixelRows);
    zox_gpu_float2(cells, pixelated ?
        pixelation_cells(zox_getv(render_texture, TextureSize), zox_getv(camera, CameraPixelRows)) : float2_zero);
}
