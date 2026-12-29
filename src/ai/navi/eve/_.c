// the chunks whose heat a chunk's voxels change, those that have one: one block's (at, from its corner) or, 0, all of its
//  - who reads a block (build.c): a place to each side of it, one under it (a head's room), and as deep as a drop over it
static void navi_dirty_by(ecs* world, entity terrain, int3 chunk_position, const byte3* at) {
    const byte depth = zox_getv(terrain, NodeDepth);
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    const int length = octree_size(depth);
    const int3 corner = int3_scale(chunk_position, length);
    const int3 first = at ? int3_add(corner, byte3_to_int3(*at)) : corner;
    const int3 last = at ? first : int3_add(corner, int3_single(length - 1));
    const int3 lower = block_position_to_chunk_position(int3_sub(first, (int3) { navi_side, 1, navi_side }), depth);
    const int3 upper = block_position_to_chunk_position(int3_add(last, (int3) { navi_side, navi_under, navi_side }), depth);
    int3 p;
    for (p.x = lower.x; p.x <= upper.x; p.x++) for (p.y = lower.y; p.y <= upper.y; p.y++) for (p.z = lower.z; p.z <= upper.z; p.z++) {
        const entity chunk = int3_hashmap_get(chunks->value, p);
        if (zox_valid(chunk) && zox_has(chunk, NaviOctree)) {
            zox_add(chunk, NaviOctreeDirty);
        }
    }
}

// a chunk's voxels changed: edited, only what reads those blocks; made or loaded, all round it
static void navi_voxels_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity terrain = zox_get_parent(world, e);
        if (!zox_valid(terrain) || !zox_has(terrain, ChunkLinks)) {
            continue;
        }
        const int3 position = zox_getv(e, ChunkPosition);
        const VoxelNodeQueue* queue = zox_has(e, VoxelNodeQueue) ? zox_get(e, VoxelNodeQueue) : NULL;
        byte edited = 0;
        for (int j = 0; queue && j < queue->count; j++) {
            if (queue->ptr[j].state == zox_voxel_queue_post) {
                navi_dirty_by(world, terrain, position, &queue->ptr[j].position);
                edited = 1;
            }
        }
        if (!edited) {
            navi_dirty_by(world, terrain, position, NULL);
        }
    }
}

// a chunk's to have its heat: worked out
static void navi_added_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_add(it->entities[i], NaviOctreeDirty);
    }
}

void zox_events_navi(ecs* world) {
    zox_on_add(navi_voxels_event, [none] chunks3.VoxelNodeDirty, [none] voxel_terrains.TerrainChunk);
    zox_on_add(navi_added_event, [none] navi.NaviOctree);
}
