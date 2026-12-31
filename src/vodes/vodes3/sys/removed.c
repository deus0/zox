// a voxel that was cleared: its block vox goes, a smashable one falls apart first (smash_break_system)
static void vode_removed(ecs* world, entity vode) {
    if (!zox_valid(vode)) {
        return;
    }
    const entity block = zox_get_link(world, vode, BlockLink);
    if (zox_valid(block) && zox_has(block, BlockSmash) && !zox_has(vode, WorldBlock)) {
        zox_add(vode, SmashBreak);
    } else {
        zox_delete(vode);
    }
}

static void remove_vodes(ecs* world, chunk_voxels voxels, byte depth, byte3_hashmap* map) {
    for (uint b = 0; map && b < map->size; b++) {
        for (const byte3_hashmap_pair* pair = map->data[b], *next; pair; pair = next) {
            next = pair->next;
            const byte3 position = byte3_of_hash(pair->key);
            if (!chunk_voxel(voxels, depth, position)) {
                vode_removed(world, pair->value);
                byte3_hashmap_remove(map, position);
            }
        }
    }
}

// cleans up vodes attached to air
void vodes_remove_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NodeDepth);
    zox_sys_in(VoxelNode);
    zox_sys_in(ChunkBlocks);
    zox_sys_out(VoxelLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NodeDepth, depth);
        zox_sys_o(VoxelLinks, links);
        zox_sys_voxels(voxels);
        // locked while written, readers can run alongside (thread_safety.md)
        spinlock* write_lock = zox_octree_lock(world, e);
        zox_octree_lock_begin(write_lock);
        remove_vodes(world, voxels, depth->value, links->value);
        zox_octree_lock_end(write_lock);
    }
    zox_sys_on_end();
} zoxd_system(vodes_remove_system);
