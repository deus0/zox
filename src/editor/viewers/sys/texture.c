static void texture_view_fit_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LayoutSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(LayoutSize, size);
        texture_view_fit(world, it->entities[i], size->value);
    }
    zox_sys_on_end();
} zoxd_system(texture_view_fit_system);
