zox_tag(ModelBorderNode);       // the latest shades' voxels next to another layer above or below: their dark (a seam)

// a voxel in range above or below a solid one outside it (not the dark): the dark, a seam between two layers
static void block_node_border(VoxelNode* voxels, byte depth, byte2 range, byte dark) {
    const ushort length = octree_size(depth);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.z = 0; p.z < length; p.z++) for (p.y = 1; p.y < length - 1; p.y++) {
        const byte voxel = getv_VoxelNode(voxels, depth, ushort3_to_byte3(p));
        if (voxel < range.x || voxel > range.y) {
            continue;
        }
        const byte up = getv_VoxelNode(voxels, depth, byte3_up(ushort3_to_byte3(p)));
        const byte down = getv_VoxelNode(voxels, depth, byte3_down(ushort3_to_byte3(p)));
        if ((up && up != dark && (up < range.x || up > range.y)) ||
            (down && down != dark && (down < range.x || down > range.y))) {
            set_VoxelNode(voxels, depth, ushort3_to_byte3(p), dark);
        }
    }
}

static void block_draw_border(ModelDraw* d) {
    block_node_border(d->voxels, d->depth, d->range, d->dark);
}
