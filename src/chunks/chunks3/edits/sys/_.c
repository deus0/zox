#include "collect.c"
#include "keep.c"
#include "save.c"
#ifndef zox_disable_net
void zox_systems_chunks3net(ecs* world);
#endif

void zox_systems_chunks3edits(ecs* world) {
    // after zoxp_update's barrier, where the voxels are written: each update is seen once in post. Shared and kept in the next zoxp_spawn.
    //  Many chunks add to one terrain's: that list locks itself (add_to_EditsNew), a chunk's own stay in order
    zox_system(
        chunk_edits_collect_system,
        zoxp_contacts,
        [in] chunks3.VoxelNodeQueue,
        [out] chunks3edits.BlockSwitches,
        [in] chunks3.ChunkPosition,
        [none] chunks3.Chunk3
    );
#ifndef zox_disable_net
    zox_systems_chunks3net(world);      // between them: what came is kept, what's kept was told
#endif
    zox_system_1(
        chunk_edits_keep_system,
        zoxp_spawn,
        [out] chunks3edits.EditsNew,
        [out] chunks3edits.EditsLinks
    );
    zox_system(
        chunk_edits_save_system,
        zoxp_update,
        [out] chunks3edits.ChunkEdits,
        [out] chunks3edits.EditsWritten,
        [in] chunks3edits.EditsPlace,
        [none] chunks3edits.EditsUnsaved
    );
}
