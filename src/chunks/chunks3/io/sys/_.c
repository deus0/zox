#include "save.c"
#include "load.c"
#include "block_table.c"

void zox_systems_chunksio(ecs* world) {
    zox_system(
        block_table_system,
        zoxp_update,
        [in] blocks.BlockLinks,
        [none] realms.Realm,
        [none] blocks.BlockTableDirty
    );
    zox_system(
        chunk3_load_system,
        zoxp_load,
        [in] chunks3.ChunkPosition,
        [in] chunks3.ChunkSize,
        [out] chunks.NodeDepth,
        [out] chunks3.VoxelNode,
        [out] ?chunks3.ChunkBlocks,
        [out] chunks3.BlockDatas,
        [out] chunks3.ActiveOctree,
        [none] chunks.ChunkTextured,
        [none] saves.Saver,
        [none] core.Initialize,
    );
    zox_system(
        chunk3_save_system,
        zoxp_save,
        [in] chunks3.VoxelNode,
        [in] ?chunks3.ChunkBlocks,
        [in] chunks3.ChunkPosition,
        [out] chunks3.VoxelNodeLock,
        [in] chunks3.BlockDatas,
        [in] chunks3.ActiveOctree,
        [none] chunks.ChunkTextured,
        [none] saves.Saver,
        [none] saves.Edited,
        [none] chunks3.ChunkUpdate,
    );
    zox_system(
        chunk3_save_dirty_system,
        zoxp_save,
        [in] chunks3.VoxelNode,
        [in] ?chunks3.ChunkBlocks,
        [in] chunks3.ChunkPosition,
        [out] chunks3.VoxelNodeLock,
        [in] chunks3.BlockDatas,
        [in] chunks3.ActiveOctree,
        [none] chunks.ChunkTextured,
        [none] saves.Saver,
        [none] saves.SaveDirty,
    );
}
