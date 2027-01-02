zox_tag(ModelRingsNode);        // rings about the y axis in the shades' lower half, brighter and darker by turns (wood)
zox_tag(ModelBandNode);         // a shell on the 4 sides in the shades' upper half, darkened, streaked (wood's bark)

// rings about the y axis through the whole block: its shades (the lower half) brighter and darker by turns, a voxel's
//  shade nudged by its ring and a vertical grain
static void block_node_rings(ColorRGBs* colors, VoxelNode* voxels, byte depth, byte2 shades, uint* random) {
    for (byte k = shades.x; k < shades.y && k < colors->length; k++) {
        color_rgb_multiply_float(&colors->value[k], k % 2 == 0 ? 0.9f : 1.3f);
    }
    const ushort size = octree_size(depth);
    const byte period = byte_max(2, size / 6);
    const byte range = byte_max(1, shades.y - shades.x + 1);
    const int centre = size / 2;
    ushort3 p;
    for (p.y = 0; p.y < size; p.y++) for (p.x = 0; p.x < size; p.x++) for (p.z = 0; p.z < size; p.z++) {
        const int dx = p.x - centre, dz = p.z - centre;
        const byte ring = ((byte) (dx * dx + dz * dz) / period) & 1;
        byte v = shades.x + noise_rand(random) % range;
        if (ring) {
            v -= v > shades.x;
        } else {
            v += v < shades.y;
        }
        if ((p.y + noise_rand(random)) & 1) {
            v -= v > shades.x;
        }
        set_VoxelNode(voxels, depth, ushort3_to_byte3(p), v);
    }
}

// a shell on the 4 sides (2 thick past 16 voxels): its shades (the upper half) darkened, streaked down the sides
static void block_node_band(ColorRGBs* colors, VoxelNode* voxels, byte depth, byte2 shades, uint* random) {
    for (byte k = shades.x; k < shades.y && k < colors->length; k++) {
        color_rgb_multiply_float(&colors->value[k], 0.6f);
    }
    const ushort size = octree_size(depth);
    const byte thickness = size > 16 ? 2 : 1;
    const byte range = byte_max(1, shades.y - shades.x + 1);
    ushort3 p;
    for (p.y = 0; p.y < size; p.y++) for (p.x = 0; p.x < size; p.x++) for (p.z = 0; p.z < size; p.z++) {
        if (p.x >= thickness && p.x < size - thickness && p.z >= thickness && p.z < size - thickness) {
            continue;
        }
        byte v = shades.x + noise_rand(random) % range;
        if ((p.y + noise_rand(random)) & 1) {
            v -= v > shades.x;
        }
        set_VoxelNode(voxels, depth, ushort3_to_byte3(p), v);
    }
}

static void block_draw_rings(ModelDraw* d) {
    block_node_rings(d->colors, d->voxels, d->depth, block_shades_lower(block_vox_shades(d->world, d->vox)), &d->random);
}

static void block_draw_band(ModelDraw* d) {
    block_node_band(d->colors, d->voxels, d->depth, block_shades_upper(block_vox_shades(d->world, d->vox)), &d->random);
}
