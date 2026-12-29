static int chunk_transition_update_compare(const void* a, const void* b) {
    const ChunkTransitionUpdate* left = a;
    const ChunkTransitionUpdate* right = b;
    return left->score < right->score ? -1 : left->score > right->score ? 1 : 0;
}

// A terrain's lod dirty chunks queued, near ones first, with one second of queue age counting as one closer distance, as the stream queue does
//  - by a query over chunks: was every terrain child looked up each frame, 7000 at a load, most of a loading frame
//  - only a group's owner queued: at a load most dirty chunks wait on a neighbour's group (900 owners of 6000 dirty)
//  - a worker's: a terrain is its row, and a chunk its own terrain's only. What it queued is swapped the next frame (chunk_mesh_transition_system,
//    which asks again if a chunk's still dirty)
void chunk_mesh_queue_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ChunkTransitionQueue);
    const double now = zox_current_time;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ChunkTransitionQueue, queue);
        queue->length = 0;
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(ChunkLodDirty);
            zox_sys_out_2(ChunkTransitionQueued);
            for (int j = 0; j < it2.count; j++) {
                const entity chunk = it2.entities[j];
                zox_sys_i_2(ChunkLodDirty, dirty);
                if (dirty->value != zox_chunk_lod_dirty_toggle || zox_get_parent(world, chunk) != e) {
                    continue;
                }
                if (zox_chunks3_atomic_transitions && !chunk_transition_owns(world, chunk)) {
                    continue;   // a neighbour's group takes it
                }
                zox_sys_o_2(ChunkTransitionQueued, queued);
                if (queued->value == 0) {
                    queued->value = now;
                }
                const double distance = zox_has(chunk, RenderDistance) ? zox_getv(chunk, RenderDistance) : 0;
                add_to_ChunkTransitionQueue(queue, (ChunkTransitionUpdate) { chunk, distance + queued->value });
            }
        }
        if (queue->length > 1) {
            qsort(queue->value, queue->length, sizeof(ChunkTransitionUpdate), chunk_transition_update_compare);
        }
    }
    zox_sys_on_end();
} zoxd_system(chunk_mesh_queue_system);
