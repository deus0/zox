static inline void model_finish_mask(ecs* world, entity model) {
    if (zox_has(model, MaskOctree)) {
        optimize_reduce_MaskOctree(zox_getm(model, MaskOctree));
    }
}

// an end node: its model's size (its voxels' bounds, or with "cube" its whole cube), meshed again
void model_end_step(ecs* world, const StackRun* s, entity vox) {
    if (!zox_has(vox, VoxelNode) || !zox_has(vox, NodeDepth)) {
        zox_logw("[End] Model [%s] has no VoxelNode", zox_getn(vox));
        return;
    }
    spinlock* lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(lock);
    const VoxelNode* voxels = zox_get(vox, VoxelNode);
    const byte depth = zox_getv(vox, NodeDepth);
    const int3 size = model_byte_input(s, zox_id(PinA)) ? int3_single(octree_size(depth)) :
        byte3_to_int3(get_bounds_VoxelNode(voxels, depth));
    zox_octree_lock_end(lock);
    zox_setv(vox, ChunkSize, size);
    model_finish_mask(world, vox);
    model_limbs_end(world, vox);
    zox_add(vox, VoxelNodeDirty);
}
