// a tree reaches out of its chunk: seen or not by its own bounds, its middle where it stands (as chunk_frustum_system does chunks)
static byte bounds_seen(ecs* world, query* query, bounds box, byte* cameras) {
    byte seen = 0;
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        zox_sys_begin_2();
        zox_sys_in_2(ProjectionMatrix);
        zox_sys_in_2(Position3D);
        zox_sys_in_2(Rotation3D);
        for (int j = 0; j < it2.count; j++) {
            zox_sys_i_2(Position3D, position);
            zox_sys_i_2(Rotation3D, rotation);
            zox_sys_i_2(ProjectionMatrix, projection);
            double3 corners[8];
            float6 camera_bounds;
            plane planes[zox_camera_planes];
            camera_frustum_get(float4x4_transform(position->value, rotation->value), projection->value, corners, &camera_bounds, planes);
            seen |= camera_sees_bounds(planes, camera_bounds, box);
            *cameras = 1;
        }
    }
    return seen;
}

void tree_frustum_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, extents);
        byte cameras = 0;
        const byte seen = bounds_seen(world, query, (bounds) { .center = position->value, .extents = extents->value }, &cameras);
        const byte hidden = cameras && !seen && !disable_frustum_culling;
        if (zox_has(e, Invisible) != hidden) {
            set_entity_render_disabled(world, e, hidden);
        }
    }
    zox_sys_on_end();
} zoxd_system(tree_frustum_system);
