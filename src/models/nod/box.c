zox_tag(ModelBlockBoxNode);     // a box of its "voxel", Shape3Position and Shape3Size in u (a 16th of a block)

// a box of its "voxel", or a round one
static void block_node_box(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    (void) run;
    const byte depth = zox_getv(vox, NodeDepth);
    int3 lower, upper;
    const block_round round = block_box_round(s, block_box_bounds(world, s, depth, &lower, &upper));
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    VoxelNode* voxels = zox_getm(vox, VoxelNode);
    const byte voxel = model_byte_input(s, zox_id(PinA));
    if (round.bulge < 0) {
        furniture_fill(voxels, depth, lower, upper, voxel);
    } else {
        for (int x = lower.x; x < upper.x; x++) for (int y = lower.y; y < upper.y; y++) for (int z = lower.z; z < upper.z; z++) {
            if (block_round_has(round, lower, upper, (int3) { x, y, z })) {
                set_VoxelNode(voxels, depth, (byte3) { x, y, z }, voxel);
            }
        }
    }
    zox_octree_lock_end(write_lock);
}
