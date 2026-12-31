// a terrain of one block at (0, 0, 0), a wall to look at, a metre a block
entity zox_tst_wall_terrain(ecs* world) {
    const entity terrain = zox_new();
    zox_setv(terrain, BlockScale, 1);
    zox_setv(terrain, NodeDepth, 1);
    ChunkLinks links = { .value = create_int3_hashmap(1) };
    zox_set_ptr(terrain, ChunkLinks, links);
    const entity wall = zox_new();
    zox_setv(wall, NodeDepth, 1);
    zox_setv(wall, VoxelNode, 0);
    set_chunk_voxel(chunk_voxels_of(world, wall), 1, byte3_zero, 1, 0);
    int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, int3_zero, wall);
    return terrain;
}
