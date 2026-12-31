// a tree made one value, open all the way down to depth
void fill_octree(VoxelNode* voctree, byte voxel, byte depth) {
    if (voctree) {
        collapse_VoxelNode(voctree);
        *voctree = octree_filled(voxel, depth);
    }
}
