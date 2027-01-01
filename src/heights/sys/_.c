#include "maps.c"
#include "landfill.c"

void zox_systems_heights(ecs* world) {
    zox_system(
        height_map_system,
        zoxp_update,
        [in] tunks.TunkLod,
        [in] tunks.TunkPosition,
        [in] tunks.BiomeMap,
        [in] rendering.RenderDistance,
        [out] core.GenerateCounter,
        [out] tunks.HeightMap,
        [none] tunks.Tunk,
        [none] heights.GenerateHeights,
        [none] !biomes.GenerateBiomes
    );
    zox_system(
        landfill_chunk_system,
        zoxp_update,
        [in] chunks3.ChunkPosition,
        [in] rendering.RenderDistance,
        [inout] chunks.NodeDepth,
        [out] core.GenerateCounter,
        [out] chunks3.VoxelNode,
        [out] ?chunks3.ChunkBlocks,
        [out] chunks3.VoxelNodeLock,
        [none] voxel_terrains.TerrainChunk,
        [none] heights.GenerateLandfill,
        [none] !core.PreInitialize,
        [none] !core.Initialize
    );
    add_system_process_counter(world, zox_id(landfill_chunk_system));
}
