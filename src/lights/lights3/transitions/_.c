#include "transition_shared.c"
#include "transition_legacy.c"
#include "transition.c"
#include "transition_queue.c"
#include "border_heal.c"

void zox_systems_light_transitions(ecs* world) {
    // a frame after a chunk's shown meshes changed, its neighbours' meshes built against another depth of it rebuild
    zox_system(
        chunk_border_heal_system,
        zoxp_update,
        [in] chunks3.ChunkNeighbors,
        [none] meshing3.ChunkShownChanged,
        [none] chunks3.Chunk3,
    );
    zox_filter(
        lod_dirty_chunks,
        [in] chunks3.ChunkLodDirty,
        [out] meshing3.ChunkTransitionQueued,
        [none] chunks3.Chunk3
    );
    zox_system_ctx(
        chunk_mesh_queue_system,
        zoxp_update,
        lod_dirty_chunks,
        [out] meshing3.ChunkTransitionQueue
    );
    // main thread: it spawns meshes. After last frame's gpu grid fills have merged, so it sees what each neighbour still owes, and what it shows is
    //  drawn this frame
    zox_system_1(
        chunk_mesh_transition_system,
        zoxp_spawn,
        [in] meshing3.ChunkTransitionQueue,
    );
    // held shown meshes build again once their chunk's relit (hidden ones, swapped out lods, stay held)
    zox_system(
        chunk_mesh_hold_system,
        zoxp_update,
        [none] rendering.ChunkMesh,
        [none] core.BuildDisabled,
        [none] !core.Disabled,
    );
}
