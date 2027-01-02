// a streamer moved, or streams its land again, this frame or the last
static inline byte zox_tst_stream_dirty(ecs* world, entity e) {
    return zox_has(e, StreamDirty) || zox_has(e, StreamUpdate);
}

// why a terrain is still Loading, its near chunks by what each waits for (as a camera sees it: meshes too)
static inline void zox_tst_stream_status(ecs* world, entity terrain, char* text, int size) {
    const StreamNearCounts counts = stream_near_counts(world, terrain, 0);
    snprintf(text, size, "near loaded [%u/%u] generating [%u] busy [%u] meshes [%u] closest queued [%i]",
        counts.loaded, stream_near_chunks(world_height(world, terrain)), counts.generating, counts.busy, counts.meshes,
        get_closest_TerrainSpawnQueue_distance((TerrainSpawnQueue*) zox_get(terrain, TerrainSpawnQueue)));
}

#include "queue.c"
#include "frustum.c"
#include "cull_frame.c"
#include "end.c"
#include "streamer_margin.c"
