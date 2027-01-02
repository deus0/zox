zox_tag(ModelGrowthRingsNode);  // rings about the y axis, light wood and a dark line by turns, wavering (wood's ends)

// rings about the y axis through the cube from its middle, 2 to 3 voxels wide (more at 32 and 64), wavering: each
//  ring light wood (the range's lightest two, a ring's own), its outer edge (late wood) its darkest two; the pith the
//  dark (the ends of a log, its sides under bark)
static void block_node_growth_rings(VoxelNode* voxels, byte depth, byte2 range, byte dark, uint* random) {
    const int length = octree_size(depth), scale = block_node_scale(length);
    float edges[64];
    byte rings = 0;
    for (float r = 0; rings < 64 && r < length; rings++) {
        r += 1.5f + scale * (0.5f + block_node_unit(random));
        edges[rings] = r;
    }
    const float wave = 6.28f * block_node_unit(random), wave2 = 6.28f * block_node_unit(random);
    const float middle = (length - 1) * 0.5f, line = float_max(1, scale * 0.5f);
    for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        const float dx = x - middle, dz = z - middle, angle = atan2f(dz, dx);
        const float out = sqrtf(dx * dx + dz * dz), calm = float_min(1, out / (4 * scale));   // the middle round
        const float radius = out * (1 + 0.08f * calm * sinf(3 * angle + wave)) + 0.5f * scale * calm * sinf(5 * angle + wave2);
        byte ring = 0;
        while (ring < rings - 1 && edges[ring] <= radius) {
            ring++;
        }
        const byte late = radius > edges[ring] - line, pith = radius < 0.7f * scale;
        const byte tone = late ? range.x + (ring & 1) : range.y - (ring & 1);
        for (int y = 0; y < length; y++) {
            const byte jitter = noise_rand(random) % 5 == 0;
            const byte voxel = pith && dark ? dark : late ? tone + jitter : tone - jitter;
            set_VoxelNode(voxels, depth, (byte3) { x, y, z }, voxel);
        }
    }
}

static void block_draw_growth_rings(ModelDraw* d) {
    block_node_growth_rings(d->voxels, d->depth, d->range, d->dark, &d->random);
}
