// a tree reaches out of its chunk: seen or not by its own bounds, its middle where it stands (as chunk_frustum_system does chunks)
void tree_frustum_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    const uint cameras_count = query_count(world, query);
    if (!cameras_count) {
        return;     // nothing culled, as chunks
    }
    float6 camera_bounds[cameras_count];
    plane camera_planes[cameras_count * zox_camera_planes];
    camera_frustums(world, query, camera_planes, camera_bounds);
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, extents);
        const bounds box = { .center = position->value, .extents = extents->value };
        byte seen = disable_frustum_culling;
        for (uint j = 0; j < cameras_count && !seen; j++) {
            seen = camera_sees_bounds(&camera_planes[j * zox_camera_planes], camera_bounds[j], box);
        }
        if (zox_has(e, Invisible) == seen) {
            set_entity_render_disabled(world, e, !seen);
        }
    }
    zox_sys_on_end();
} zoxd_system(tree_frustum_system);
