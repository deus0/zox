void builder_build_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxName, name);
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        if (builder_ready(world, e, name->value)) {
            spawn_builder_graph_pieces(world, e, builder_graph_find(world, name->value), position->value, rotation->value, zox_get_link(world, e, BuilderSolidLink), find_color_theme_over(world, e));
            zox_remove(e, BuilderWaits);
            zox_add(e, BuilderDone);
        }
    }
    zox_sys_on_end();
} zoxd_system(builder_build_system);
