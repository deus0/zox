void zox_events_chests(ecs* world) {
    zox_on_add(chest_on_spawned, [in] blocks.VoxelLocalPosition, [none] vodes3.BlockSpawned,
        (blocks.BlockLink, *), (chunks3.ChunkLink, *));
}