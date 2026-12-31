// tst: combine_far, a body over 255 voxels long (Character Res 7) has its far part where it was placed, not wrapped to a byte's
//  - run: bash bsh/tst.sh combine_far
#define zox_tst_combine_far_depth 9
#define zox_tst_combine_far_x 300

static void zox_tst_combine_far_check(ecs* world) {
    const entity near = zox_tst_combine_colors_vox(world, 8, 0, 0);
    const entity far = zox_tst_combine_colors_vox(world, 8, 0, 1);
    const entity e = zox_tst_combine_colors_body(world, near, near);
    zox_setm(e, NodeDepth, zox_tst_combine_far_depth);
    zox_getm(e, CombineList)->value[1] = far;
    zox_getm(e, CombinePositions)->value[1] = (ushort3) { zox_tst_combine_far_x, 0, 0 };
    zox_add(e, CombineVox);
    zox_run(world, zox_id(combine_vox_system));
    // in its far half
    const VoxelNode* body = zox_get(e, VoxelNode);
    const VoxelNode half = octree_part(*body, byte3_octree_array_index((byte3) { 1, 0, 0 })), first = octree_part(*body, 0);
    int gone = 0, wrapped = 0;
    for (int i = 0; i < 8; i++) {
        byte3 at = zox_tst_combine_colors_at(i);
        const byte low = zox_tst_combine_far_x - 256 + at.x;
        at.x = low;
        gone += !getv_VoxelNode(&half, zox_tst_combine_far_depth - 1, at);
        wrapped += getv_VoxelNode(&first, zox_tst_combine_far_depth - 1, at);
    }
    zox_tst_check(!gone, "[%i] of the far part's 8 voxels aren't at [%i]", gone, zox_tst_combine_far_x);
    zox_tst_check(!wrapped, "[%i] of them are [256] voxels short of it", wrapped);
    zox_delete(e);
    zox_delete(near);
    zox_delete(far);
}
