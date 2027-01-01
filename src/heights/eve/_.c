void zox_events_heights(ecs* world) {
    zox_on_add(tunk_heights_generate_event, [out] core.GenerateCounter, [none] tunks.Tunk, [none] core.Generating);
    zox_on_add(chunk_landfill_generate_event, [out] core.GenerateCounter, [none] voxel_terrains.TerrainChunk,
        [none] !saves.Loaded, [none] core.Generating);
}