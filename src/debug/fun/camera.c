byte zox_camera_gizmos = 0;

void camera_planes_draw_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(CameraPlanes);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(CameraPlanes, planes);
        draw_planes(world, planes->value, 6);
    }
    zox_sys_on_end();
} zoxd_system(camera_planes_draw_system);

void camera_debug_system(iter* it) {
    zox_sys_on_begin();
    // const float line_length = 1024;
    double spawn_life_time = 1.05;
    const color_rgb hit_color = { 0, 255, 0 };
    const color_rgb miss_color = { 255, 0, 0 };
    // const bounds test_bounds = { .center = (float3) { 0, 16, 0 }, .extents = (float3) { 1, 1, 1 } }
    const float3 extents = (float3) { 6, 6, 6 };
    const int bounds_rows = 24;
    const int bounds_columns = 24;
    const int bounds_layers = 4;
    const int num_bounds = bounds_rows * bounds_columns * bounds_layers;
    bounds test_bounds[num_bounds];
    int c = 0;
    for (int i = 0; i < bounds_rows; i++) {
        for (int j = 0; j < bounds_columns; j++) {
            for (int k = 0; k < bounds_layers; k++) {
                test_bounds[c++] = (bounds) {
                    .center = { i * 16 - (bounds_rows * 16 / 2), 32 + k * 16 - (bounds_layers * 16 / 2), j * 16 - (bounds_columns * 16 / 2) },
                    .extents = extents };
            }
        }
    }
    zox_sys_world()
    zox_sys_begin()
    zox_sys_in(CameraPlanes)
    for (int i = 0; i < it->count; i++) {
        zox_sys_e()
        zox_sys_i(CameraPlanes, cameraPlanes)
        if (e != main_cameras[0]) continue;
        // when this works, disable renders based on frustum checks
        // byte is_seen = is_in_frustum(cameraPlanes->value, test_bounds);
        //color_rgb cube_color = miss_color;
        //if (is_seen) cube_color = hit_color;
        //spawn_cube_lines(world, test_bounds.center, test_bounds.extents, 12, spawn_life_time, cube_color);
        //if (is_seen) zox_log(" > looking at bounds\n")
        //else zox_log(" - looking away from bounds\n")
        for (int j = 0; j < num_bounds; j++) {
            color_rgb cube_color = miss_color;
            if (is_in_frustum(cameraPlanes->value, test_bounds[j], 1)) {
                cube_color = hit_color;
            }
            spawn_cube_lines(world, test_bounds[j].center, test_bounds[j].extents, 12, cube_color, spawn_life_time);
        }
    }
    zox_sys_on_end();
} zoxd_system(camera_debug_system);
