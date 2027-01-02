zox_tag(ModelLayerNode);        // a band of random shades over the top (a grass top)

// a band over the top, its bottom a third down less up to 5 a column, of random shades in range: a grass top
static void block_node_layer(VoxelNode* voxels, byte depth, byte2 range, uint* random) {
    const ushort length = octree_size(depth);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.z = 0; p.z < length; p.z++) {
        const byte bottom = length - length / 3 - noise_rand(random) % 6;
        for (p.y = bottom; p.y < length; p.y++) {
            set_voxel_safe(voxels, depth, ushort3_to_byte3(p), range.x + noise_rand(random) % (range.y - range.x));
        }
    }
}

static void block_draw_layer(ModelDraw* d) {
    block_node_layer(d->voxels, d->depth, d->range, &d->random);
}
