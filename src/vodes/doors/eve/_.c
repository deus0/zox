void zox_events_doors(ecs* world) {
    zox_on_add(door_on_spawned, [in] blocks.VoxelLocalPosition, [none] vodes3.BlockSpawned,
        (blocks.BlockLink, *), (chunks3.ChunkLink, *));
    zox_on_add(on_door_sound, [none] doors.DoorSound);
}