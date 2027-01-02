zox_tag(ModelGrainNode);        // each voxel a shade up or down at random (fine grain)

// each voxel of range a shade up or down, one in two as it is: fine grain
static void block_node_grain(VoxelNode* voxels, byte depth, byte2 range, uint* random) {
    const ushort length = octree_size(depth);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
        const uint roll = noise_rand(random) % 4;
        block_shade_at(voxels, depth, ushort3_to_byte3(p), range, roll == 0 ? -1 : roll == 1 ? 1 : 0);
    }
}

static void block_draw_grain(ModelDraw* d) {
    block_node_grain(d->voxels, d->depth, d->range, &d->random);
}
