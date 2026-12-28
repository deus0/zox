static void model_view_fit_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        model_view_fit(world, it->entities[i]);
    }
    zox_sys_on_end();
} zoxd_system(model_view_fit_system);

static void view_orbit_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(Rotation3D);
    zox_sys_in(ViewOrbit);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(ViewOrbit, orbit);
        zox_sys_o(Position3D, position);
        position->value = float3_add(orbit->value.centre, float4_rotate_float3(rotation->value, (float3) { 0, 0, orbit->value.distance }));
    }
    zox_sys_on_end();
} zoxd_system(view_orbit_system);
