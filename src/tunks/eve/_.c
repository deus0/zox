void zox_events_tunks(ecs* world) {
    zox_observer(tunk_generated_event, EcsOnRemove, [in] tunks.Chunk3Stack, [none] tunks.Tunk, [none] core.Generating);
    zox_observe(tunk_map_colors_made, EcsOnRemove, [none] tunks.TunkMapColorsAsked);
    zox_on_add(tunk_map_colors_dirty, [none] chunks3.VoxelNodeDirty, [none] chunks3.ChunkPosition);
}