// tst: vox_bounds, the box of a model's voxels (vox_filled_bounds), what an item is held, sold and dropped as big as
//  - one 256 voxels a side, as a coat at Character Res 6 is: its last voxel is one past what a byte counts to, and it never came to an end
//  - two voxels far apart, and none
//  - run: bash bsh/tst.sh vox_bounds
static byte tst_vox_bounds_ready(ecs* world) {
    (void) world;
    return 1;
}

static void tst_vox_bounds_check(ecs* world) {
    const byte depth = 8;
    const entity e = zox_new();
    zox_setv(e, NodeDepth, depth);
    zox_setv(e, ChunkSize, int3_single(octree_size(depth)));
    zox_set(e, VoxelNode, octree_leaf_init(0));
    int3 low, high;
    zox_tst_check(!vox_filled_bounds(world, e, &low, &high), "a model with no voxels has a box");
    VoxelNode* voxels = zox_getm(e, VoxelNode);
    set_VoxelNode(voxels, depth, (byte3) { 3, 255, 7 }, 1);
    set_VoxelNode(voxels, depth, (byte3) { 200, 12, 9 }, 1);
    zox_tst_check(vox_filled_bounds(world, e, &low, &high) && int3_equals(low, (int3) { 3, 12, 7 }) && int3_equals(high, (int3) { 200, 255, 9 }),
        "its box is from [%i %i %i] to [%i %i %i]", low.x, low.y, low.z, high.x, high.y, high.z);
    zox_delete(e);
}
