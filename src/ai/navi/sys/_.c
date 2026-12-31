// a chunk's heat worked out again (NaviOctreeUpdate, eve/ says when), set whole at the merge
void navi_build_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ChunkPosition);
    zox_sys_in(NodeDepth);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ChunkPosition, position);
        zox_sys_i(NodeDepth, depth);
        const entity terrain = zox_get_parent(world, e);
        const entity realm = zox_valid(terrain) ? zox_get_parent(world, terrain) : 0;
        if (!zox_valid(realm) || !zox_has(realm, BlockLinks)) {
            continue;
        }
        // how far each of its columns is from people
        const int length = octree_size(depth->value), side = length / navi_warm_cell;
        byte warm[side * side];
        memset(warm, navi_mild, sizeof(warm));
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(BlockPosition2);
            zox_sys_in_2(ZoneSize);
            for (int j = 0; j < it2.count; j++) {
                zox_sys_i_2(BlockPosition2, middle);
                zox_sys_i_2(ZoneSize, size);
                for (int c = 0; c < side * side; c++) {
                    const int2 at = { position->value.x * length + (c / side * 2 + 1) * navi_warm_cell / 2,
                        position->value.z * length + (c % side * 2 + 1) * navi_warm_cell / 2 };
                    const float dx = float_max(0, abs(at.x - middle->value.x) - size->value.x / 2.0f);
                    const float dz = float_max(0, abs(at.y - middle->value.y) - size->value.y / 2.0f);
                    warm[c] = byte_max(warm[c], navi_warmth(sqrtf(dx * dx + dz * dz)));
                }
            }
        }
        zox_sys_query_end();
        NaviOctree octree = octree_leaf_init(navi_none);
        navi_build(world, terrain, realm, position->value, depth->value, warm, &octree);
        zox_set_ptr(e, NaviOctree, octree);
        zox_add(e, NaviBuiltDirty);
        collapse_NaviOctree(&octree);
    }
    zox_sys_on_end();
} zoxd_system(navi_build_system);


void zox_systems_navi(ecs* world) {
    zoxd_system_dirty(NaviOctree);
    zoxd_system_dirty(NaviBuilt);
    zox_filter(settled_zones, [in] blocks.BlockPosition2, [in] regions.ZoneSize, [none] regions.ZoneSettled);
    zox_system_ctx(
        navi_build_system,
        zoxp_update,
        settled_zones,
        [in] chunks3.ChunkPosition,
        [in] chunks.NodeDepth,
        [none] navi.NaviOctree,
        [none] navi.NaviOctreeUpdate,
        [none] !core.Generating
    );
}
