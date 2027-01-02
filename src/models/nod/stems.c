zox_tag(ModelStemsNode);        // stems up from the bottom in the shades' lower half, tops in the upper (flowers)

static inline void block_set_inside(VoxelNode* voxels, byte depth, int x, int y, int z, byte voxel) {
    const int size = octree_size(depth);
    if (x >= 0 && y >= 0 && z >= 0 && x < size && y < size && z < size) {
        set_VoxelNode(voxels, depth, (byte3) { x, y, z }, voxel);
    }
}

// stems up from the bottom (a quarter to a whole block high, leaning now and then) in the lower shades, each its top
//  (a cross, a cluster, a ring or a bud) one upper shade, now and then withered (the dark); small blocks stalks only
static void block_node_stems(VoxelNode* voxels, byte depth, byte2 stem, byte2 top, byte dark, uint* random) {
    if (depth == 0) {
        set_VoxelNode(voxels, depth, byte3_zero, dark);
        return;
    }
    fill_octree(voxels, 0, depth);   // air (a regenerate's old stems gone)
    const ushort size = octree_size(depth);
    const byte stalks_only = depth <= 2;
    const byte margin = stalks_only ? 0 : byte_max(1, size / 8);
    const int area = size * size;
    const int count = 1 + area / 64 + noise_rand(random) % (1 + area / 24);
    const byte stem_range = byte_max(1, stem.y - stem.x + 1), top_range = byte_max(1, top.y - top.x + 1);
    for (int i = 0; i < count; i++) {
        int x = margin + noise_rand(random) % byte_max(1, size - margin * 2);
        int z = margin + noise_rand(random) % byte_max(1, size - margin * 2);
        const int height = byte_max(1, size / 4) + noise_rand(random) % byte_max(1, size - size / 4);
        for (int y = 0; y < height; y++) {
            const byte shade = stem.x + noise_rand(random) % stem_range;
            if (y > 2 && noise_rand(random) % 8 == 0) {   // a lean: a step sideways, joined by its face
                block_set_inside(voxels, depth, x, y, z, shade);
                x += noise_rand(random) % 2 ? 1 : -1;
                x = x < 0 ? 1 : x >= size ? size - 2 : x;   // off the side: back the other way
            }
            block_set_inside(voxels, depth, x, y, z, shade);
        }
        const byte kind = stalks_only ? 3 : noise_rand(random) % 5;
        const byte petal = noise_rand(random) % 10 == 0 ? dark : top.x + noise_rand(random) % top_range;
        const int y = height;
        block_set_inside(voxels, depth, x, y, z, petal);
        if (kind <= 2) {            // a cross, a cluster (a cross, corners now and then, its middle raised), a disc
            block_set_inside(voxels, depth, x + 1, y, z, petal);
            block_set_inside(voxels, depth, x - 1, y, z, petal);
            block_set_inside(voxels, depth, x, y, z + 1, petal);
            block_set_inside(voxels, depth, x, y, z - 1, petal);
        }
        if (kind >= 1 && kind <= 2) {
            for (int dx = -1; dx <= 1; dx += 2) for (int dz = -1; dz <= 1; dz += 2) {
                if (kind == 2 || noise_rand(random) % 2) {
                    block_set_inside(voxels, depth, x + dx, y, z + dz, petal);
                }
            }
        }
        if (kind == 1) {
            block_set_inside(voxels, depth, x, y + 1, z, petal);
        }                           // kinds 3 and 4: a bud, its one voxel
    }
}

static void block_draw_stems(ModelDraw* d) {
    const byte2 shades = block_vox_shades(d->world, d->vox);
    block_node_stems(d->voxels, d->depth, block_shades_lower(shades), block_shades_upper(shades), block_vox_dark(d->world, d->vox), &d->random);
}
