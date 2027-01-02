// whether a terrain is streamed by no camera: a player with no screen, whose land has no meshes to wait for
static byte terrain_unseen(ecs* world, query* query, entity terrain) {
    byte streamed = 0, seen = 0;
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        for (int i = 0; i < it2.count; i++) {
            const entity e = it2.entities[i];
            if (zox_get_link(world, e, StreamLink) == terrain) {
                streamed = 1;
                seen |= zox_has(e, CameraPlanes);
            }
        }
    }
    return streamed && !seen;
}

// A state checker for stream loading
// Loading ends once the chunks near the streamer are done (RenderDistance <= terrain_lod_near),
// the far ones keep streaming in after (spawn queue is sorted by distance, closest first)
void stream_end_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ChunkLinks);
    zox_sys_in(TerrainSpawnQueue);
    zox_sys_out(StreamLoaded);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ChunkLinks, chunks);
        zox_sys_i(TerrainSpawnQueue, queue);
        zox_sys_o(StreamLoaded, loaded);
        if (!chunks->value || !chunks->value->size) {
            continue;
        }
        const StreamNearCounts counts = stream_near_counts(world, e, terrain_unseen(world, query, e));
        loaded->value = counts.loaded;
        // near columns still waiting in the spawn queue
        const byte queued = get_closest_TerrainSpawnQueue_distance((TerrainSpawnQueue*) queue) <= terrain_lod_near;
        if (!queued && !counts.generating && !counts.busy && !counts.meshes &&
            counts.loaded >= stream_near_chunks(world_height(world, e)))
        {
            zox_remove(e, Loading);
        }
    }
    zox_sys_on_end();
} zoxd_system(stream_end_system);
