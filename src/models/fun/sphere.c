void voctree_fill_sphere(VoxelNode* voctree, byte ndepth, byte value, byte3 center, byte radius) {
    const ushort length = octree_size(ndepth);
    ushort3 pposition;
    for (pposition.x = 0; pposition.x < length; pposition.x++) {
        for (pposition.y = 0; pposition.y < length; pposition.y++) {
            for (pposition.z = 0; pposition.z < length; pposition.z++) {
                byte distance = byte3_distance(ushort3_to_byte3(pposition), center);
                if (distance > radius) {
                    continue;
                }
                set_voxel_safe(voctree, ndepth, ushort3_to_byte3(pposition), value);
            }
        }
    }
}
