zox_tag(ModelFieldNode);        // waves through the cube, a voxel's height on the palette (sand)

// a field of intertwined waves through the cube, each voxel its height on the range's colours: sand's
static void block_node_field(VoxelNode* voxels, byte depth, byte2 range) {
    const ushort size = octree_size(depth);
    const float turn = 6.28318530718f / size;
    ushort3 p;
    for (p.x = 0; p.x < size; p.x++) for (p.y = 0; p.y < size; p.y++) for (p.z = 0; p.z < size; p.z++) {
        const float x = turn * p.x, y = turn * p.y, z = turn * p.z;
        float f = sinf(x * 3 + cosf(z * 2)) + sinf(y * 4 + cosf(x * 3)) + sinf(z * 5 + cosf(y * 2));
        f += 0.7f * sinf(x + y + z) + 0.5f * cosf(2 * x - y + z) + 0.4f * sinf(3 * z - x);
        f = (f + 4.6f) / 9.2f;
        f = f < 0 ? 0 : f > 1 ? 1 : f;
        set_VoxelNode(voxels, depth, ushort3_to_byte3(p), range.x + (byte) (f * (range.y - range.x)));
    }
}

static void block_draw_field(ModelDraw* d) {
    block_node_field(d->voxels, d->depth, d->range);
}
