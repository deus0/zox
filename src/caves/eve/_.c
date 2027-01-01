void zox_events_caves(ecs* world) {
    zox_on_add(region_caves_generate_event, [out] core.GenerateCounter, [none] regions.Region, [none] core.Generating);
    zox_on_add(chunk_caves_generate_event, [out] core.GenerateCounter, [none] voxel_terrains.TerrainChunk,
        [none] !saves.Loaded, [none] core.Generating);
}