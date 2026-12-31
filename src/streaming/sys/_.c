#include "stream_point.c"
#include "frustum.c"
#include "frustum_trees.c"
#include "stream_end.c"
#include "settings.c"
zoxc_system_dirty(Stream);
zoxc_system_dirty(Stream2);

void zox_systems_streaming(ecs* world) {
    zoxd_system_dirty(Stream);
    zoxd_system_dirty(Stream2);
    zox_system(
        stream_position_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [out] streaming.StreamPosition,
        [out] streaming.StreamPosition2,
        [none] streaming.Streamer
    );
    zox_filter(
        frustum_cameras,
        [in] cameras.ProjectionMatrix,      // the fewest first: flecs goes over every table with it
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [none] cameras.CameraPlanes,
        [none] streaming.Streamer
    );
    // by this frame's cameras, for this frame's draws: by last frame's view, chunks turned to stayed hidden a frame (the
    //  flyby's holes on a turn). Beside the cameras' own systems, their run ends with the merge before the main thread draws
    zox_system_ctx(
        chunk_frustum_system,
        zoxp_matrices,
        frustum_cameras,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [in] chunks3.VoxelNode,
        [in] ?chunks3.ChunkBlocks,
        [none] streaming.StreamedChunk
    );
    zox_system_ctx(
        tree_frustum_system,
        zoxp_matrices,
        frustum_cameras,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [none] blocks.BlockTree
    );
    // add_system_process_counter(world, zox_id(chunk_frustum_system));
    // zox_set(zox_id(chunk_frustum_system), SystemDeltaMax, {  zox_lag_cutoff * 2 });
    // streams
    // main thread: it writes three globals the load bar and tests read and calls StreamEndEvent through a pointer
    zox_filter(stream_end_streamers, [none] streaming.Streamer);
    zox_system_ctx_1(
        stream_end_system,
        zoxp_spawn,
        stream_end_streamers,
        [in] chunks3.ChunkLinks,
        [in] streaming.TerrainSpawnQueue,
        [in] StreamEndEvent,
        [none] core.Loading,
    );
    // Settings
    // its settings: spawned under the settings entity, applied when one changes
    streaming_settings_events(world);
}
