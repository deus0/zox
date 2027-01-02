zox_tag(ModelStrataNode);       // bands across the cube a shade lighter or darker (rock, earth)

// bands across the cube 1 to 3 voxels deep, each a shade lighter, darker or as it is, their edges wavering a
//  voxel: layered rock and earth
static void block_node_strata(VoxelNode* voxels, byte depth, byte2 range, uint* random) {
    const ushort length = octree_size(depth);
    int shifts[length];
    for (int y = 0; y < length;) {
        const int shift = (int) (noise_rand(random) % 3) - 1;
        for (int k = 1 + noise_rand(random) % 3; k > 0 && y < length; k--, y++) {
            shifts[y] = shift;
        }
    }
    const uint waver = noise_rand(random);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.z = 0; p.z < length; p.z++) {
        const int lift = ((p.x + waver) / 3 + (p.z + (waver >> 8)) / 4) & 1;
        for (p.y = 0; p.y < length; p.y++) {
            block_shade_at(voxels, depth, ushort3_to_byte3(p), range, shifts[p.y + lift < length ? p.y + lift : p.y]);
        }
    }
}

static void block_draw_strata(ModelDraw* d) {
    block_node_strata(d->voxels, d->depth, d->range, &d->random);
}
