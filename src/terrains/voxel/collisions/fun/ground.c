// a voxel terrain as colliders3 reads it (collider_grid3), both parts on their caller's stack

// what a block is to a body (collider_cell_*): an invalid one is air, one without a BlockCollider solid
byte block_cell_of(ecs* world, entity block) {
    if (!zox_valid(block)) {
        return 0;
    }
    const BlockCollider* collider = zox_get(block, BlockCollider);
    const byte value = collider ? collider->value : zox_block_solid;
    return value == zox_block_air ? 0 : collider_cell_solid |
        (value == zox_block_open ? collider_cell_open : value == zox_block_stairs ? collider_cell_step : 0);
}

// the realm whose blocks a terrain is made of, 0 if it has nothing to meet
entity voxel_ground_realm(ecs* world, entity terrain) {
    const entity realm = zox_get_link(world, terrain, RealmLink);
    return zox_has(terrain, ChunkLinks) && zox_valid(realm) && zox_has(realm, BlockLinks) && zox_getv(terrain, BlockScale) > 0 ? realm : 0;
}

// a terrain's grid, holding nothing yet; cells: its realm's block_cell_of, once for a run of bodies on it
collider_grid3 voxel_ground(ecs* world, entity terrain, link_table* cells) {
    return (collider_grid3) { .cells = cells, .scale = zox_getv(terrain, BlockScale), .depth = zox_getv(terrain, NodeDepth),
        .stride = sizeof(VoxelNode), .type_offset = octree_type_offset_VoxelNode, .active_stride = sizeof(ActiveOctree) };
}

// the trees of the chunks it holds (collider_grid3_hold), air where none is loaded, read locked until zox_octree_locks_read_end
//  (doc/engine/thread_safety.md): how many are, `locks` has room for them all
int voxel_ground_trees(ecs* world, const ChunkLinks* chunks, collider_grid3* grid, collider_tree3* trees, spinlock** locks) {
    grid->trees = trees;
    int held = 0, locked = 0;
    for (int z = 0; z < grid->size.z; z++) for (int y = 0; y < grid->size.y; y++) for (int x = 0; x < grid->size.x; x++, held++) {
        const entity chunk = int3_hashmap_get(chunks->value, (int3) { grid->from.x + x, grid->from.y + y, grid->from.z + z });
        const VoxelNode* voxels = zox_valid(chunk) ? zox_get(chunk, VoxelNode) : NULL;
        trees[held] = (collider_tree3) { 0 };
        if (voxels) {
            trees[held] = (collider_tree3) { voxels, zox_get(chunk, ActiveOctree), zox_getv(chunk, NodeDepth) };
            spinlock* lock = zox_octree_lock(world, chunk);
            if (lock) {
                locks[locked++] = lock;
            }
        }
    }
    zox_octree_locks_read_begin(locks, locked);
    for (int i = 0; i < held; i++) {
        if (!active_octree_any(trees[i].actives)) {
            trees[i].actives = NULL;
        }
    }
    return locked;
}
