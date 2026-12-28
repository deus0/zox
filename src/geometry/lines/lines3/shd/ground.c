typedef struct {
    gint vertex_position;
    gint mvp_matrix;
    gint eye;
    gint zero;
    gint line_color;
    gint x_color;
    gint z_color;
} MaterialGroundGrid;
zoxc_custom(MaterialGroundGrid);

MaterialGroundGrid create_MaterialGroundGrid(guint material) {
    return (MaterialGroundGrid) {
        .vertex_position = zox_gpu_get_material_attribute(material, "vertex_position"),
        .mvp_matrix = zox_gpu_get_material_property(material, "mvp_matrix"),
        .eye = zox_gpu_get_material_property(material, "eye"),
        .zero = zox_gpu_get_material_property(material, "zero"),
        .line_color = zox_gpu_get_material_property(material, "line_color"),
        .x_color = zox_gpu_get_material_property(material, "x_color"),
        .z_color = zox_gpu_get_material_property(material, "z_color"),
    };
}

static void material_ground_grid_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const MaterialGroundGrid data = create_MaterialGroundGrid(zox_getv(it->entities[i], MaterialGPULink));
        zox_set_data(it->entities[i], MaterialGroundGrid, data);
    }
}
