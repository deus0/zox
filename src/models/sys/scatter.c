// a scatter node: each voxel at its model's depth becomes its PinA "voxel" by its PinB "chance" (a percent), else
//  stays as it was; its inputs ByteValues, their own or wired to variables (a run's own first)
//  - seeded by its run's seed (its model's at first), moved on each time: a seed scatters the same voxels each run,
//    a repeated scatter (a repeat node's target) other voxels each time
//  - the tree's made again, open all the way down to the model's depth (a closed node's children are what it was)
static VoxelNode voctree_scattered(VoxelNode node, byte depth, byte voxel, byte chance, uint seed, uint* index) {
    if (!depth) {
        return octree_leaf(seed_rand(seed + (*index)++) % 100 < chance ? voxel : octree_value(node));
    }
    VoxelNode kids[octree_length];
    for (byte i = 0; i < octree_length; i++) {
        kids[i] = voctree_scattered(octree_part(node, i), depth - 1, voxel, chance, seed, index);
    }
    return octree_join(kids, octree_value(node));
}

void model_scatter_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    if (!zox_has(vox, NodeDepth) || !zox_has(vox, VoxelNode)) {
        zox_loge("[scatter] model [%s] has no voxels", zox_getn(vox));
        return;
    }
    const byte voxel = model_byte_input(s, zox_id(PinA));
    const byte chance = model_byte_input(s, zox_id(PinB));
    if (!run->seed) {
        run->seed = zox_has(vox, Seed) ? zox_getv(vox, Seed) : 0;
    }
    run->seed = seed_rand((uint) run->seed * 2654435761u + voxel * 40503u + 7u);
    uint index = 0;
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    VoxelNode* tree = zox_getm(vox, VoxelNode);
    const VoxelNode scattered = voctree_scattered(*tree, zox_getv(vox, NodeDepth), voxel, chance, (uint) run->seed, &index);
    collapse_VoxelNode(tree);
    *tree = scattered;
    zox_octree_lock_end(write_lock);
    zox_add(vox, VoxelNodeDirty);
}
