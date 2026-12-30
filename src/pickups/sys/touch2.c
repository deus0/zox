// 2D pickups touched by who picks up: by their distance, a pickup at a time against the few that do (spheres' 2D twin)
void pickup2_touch_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_query();
    zox_sys_begin();
    zox_sys_in(Position2);
    zox_sys_in(SphereRadius);
    zox_sys_in(CollisionDisabled);
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        zox_sys_begin_2();
        zox_sys_in_2(Position2);
        zox_sys_in_2(SphereRadius);
        for (int j = 0; j < it2.count; j++) {
            zox_sys_e_2();
            zox_sys_i_2(Position2, position2);
            zox_sys_i_2(SphereRadius, reach);
            for (int i = 0; i < it->count; i++) {
                if (!CollisionDisabled_[i].value && float2_distance(Position2_[i].value, position2->value) < SphereRadius_[i].value + reach->value) {
                    on_overlap_pickup(world, it->entities[i], e2);
                }
            }
        }
    }
    zox_sys_query_end();
    zox_sys_on_end();
} zoxd_system(pickup2_touch_system);
