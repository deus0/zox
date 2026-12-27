// turns billboards to face their closest camera, what's under them is placed by it (root_place3_system)
void billboard_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_query();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_out(Rotation3D);
    float closest[it->count];
    for (int i = 0; i < it->count; i++) {
        closest[i] = -1;
    }
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        zox_sys_begin_2();
        zox_sys_in_2(Position3D);
        zox_sys_in_2(Rotation3D);
        for (int j = 0; j < it2.count; j++) {
            zox_sys_i_2(Position3D, camera_position);
            zox_sys_i_2(Rotation3D, camera_rotation);
            const float4 turned = quaternion_without_roll(camera_rotation->value);
            for (int i = 0; i < it->count; i++) {
                const float distance = float3_distance_squared(Position3D_[i].value, camera_position->value);
                if (closest[i] == -1 || distance < closest[i]) {
                    closest[i] = distance;
                    Rotation3D_[i].value = turned;
                }
            }
        }
    }
    zox_sys_query_end();
    zox_sys_on_end();
} zoxd_system(billboard_system);
