zox_tag(ModelRubbleNode);       // piles of small stones on the floor, chips around them (rubble, debris)

// a stone: an ellipsoid of radii r at c, broken flat on the side of cut (each -1 to 1), of tone, a shade lighter on
//  top and darker below, set where it's air; heights: its columns' tops
static void block_rubble_stone(VoxelNode* voxels, byte depth, int3 c, int3 r, int3 cut, byte tone, byte2 range,
    int length, byte heights[length][length]) {
    for (int x = -r.x; x <= r.x; x++) for (int y = -r.y; y <= r.y; y++) for (int z = -r.z; z <= r.z; z++) {
        const int3 q = { c.x + x, c.y + y, c.z + z };
        const float d = (float) (x * x) / (r.x * r.x) + (float) (y * y) / (r.y * r.y) + (float) (z * z) / (r.z * r.z);
        const float side = (float) (x * cut.x) / r.x + (float) (y * cut.y) / r.y + (float) (z * cut.z) / r.z;
        if (d > 1.1f || side > 0.5f || q.x < 0 || q.y < 0 || q.z < 0 || q.x >= length || q.y >= length || q.z >= length ||
                getv_VoxelNode(voxels, depth, (byte3) { q.x, q.y, q.z })) {
            continue;
        }
        const int shade = tone + (y * 3 > r.y) - (y * 3 < -r.y);
        set_VoxelNode(voxels, depth, (byte3) { q.x, q.y, q.z }, int_clamp(shade, range.x, range.y));
        heights[q.x][q.z] = byte_max(heights[q.x][q.z], q.y + 1);
    }
}

// 2 or 3 piles of small broken stones on the floor (scaled), each stone dropped onto the column under its middle,
//  sunk into the pile, a tone each from range; then chips, a voxel or so of the dark or a shade, scattered around
static void block_node_rubble(VoxelNode* voxels, byte depth, byte2 range, byte dark, uint* random) {
    const int length = octree_size(depth), scale = block_node_scale(length);
    if (range.y < range.x + 2) {
        return;
    }
    fill_octree(voxels, 0, depth);   // air (a regenerate's old rubble gone)
    byte heights[length][length];
    memset(heights, 0, sizeof(heights));
    const int piles = 2 + noise_rand(random) % 2;
    for (int i = 0; i < piles; i++) {
        const int radius = (3 + noise_rand(random) % 4) * scale;
        const int x = noise_rand(random) % length, z = noise_rand(random) % length;
        const int stones = 3 + radius * radius / (2 * scale * scale);
        for (int k = 0; k < stones; k++) {
            const float angle = 6.2831853f * block_node_unit(random);
            const float out = radius * sqrtf(block_node_unit(random));
            const int sx = int_clamp(x + (int) (cosf(angle) * out), 0, length - 1);
            const int sz = int_clamp(z + (int) (sinf(angle) * out), 0, length - 1);
            const int wide = scale * (1 + noise_rand(random) % 2), deep = scale * (1 + noise_rand(random) % 2);
            const int3 r = { wide, int_max(1, int_min(wide, deep) * 2 / 3 + (int) (noise_rand(random) % 2)), deep };
            const int floor = heights[sx][sz];   // its middle's column's top
            const byte tone = range.x + 1 + noise_rand(random) % (range.y - range.x - 1);
            const int3 cut = { (int) (noise_rand(random) % 3) - 1, (int) (noise_rand(random) % 2), (int) (noise_rand(random) % 3) - 1 };
            if (floor < length / 3) {
                block_rubble_stone(voxels, depth, (int3) { sx, floor + (r.y + 1) / 2, sz }, r, cut, tone, range, length, heights);
            }
        }
    }
    const int chips = 4 + noise_rand(random) % 6, chip = int_max(1, scale / 2);
    for (int i = 0; i < chips; i++) {
        const int x = noise_rand(random) % (length - chip + 1), z = noise_rand(random) % (length - chip + 1);
        const byte voxel = noise_rand(random) % 2 ? dark : range.x + noise_rand(random) % (range.y - range.x + 1);
        for (int cx = x; cx < x + chip; cx++) for (int cz = z; cz < z + chip; cz++) for (int y = 0; y < chip; y++) {
            const byte3 p = { cx, heights[cx][cz] + y, cz };
            if (p.y < length && !getv_VoxelNode(voxels, depth, p)) {
                set_VoxelNode(voxels, depth, p, voxel);
            }
        }
    }
}

static void block_draw_rubble(ModelDraw* d) {
    block_node_rubble(d->voxels, d->depth, d->range, d->dark, &d->random);
}
