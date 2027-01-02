zox_tag(ModelSunNode);          // lit from above: the top lighter, the bottom darker, under air lighter

// lit from above: the top third a shade lighter, the bottom third a shade darker, a voxel under air lighter again
static void block_node_sun(VoxelNode* voxels, byte depth, byte2 range) {
    const ushort length = octree_size(depth);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.z = 0; p.z < length; p.z++) for (p.y = 0; p.y < length; p.y++) {
        const byte open = p.y < length - 1 && !getv_VoxelNode(voxels, depth, byte3_up(ushort3_to_byte3(p)));
        block_shade_at(voxels, depth, ushort3_to_byte3(p), range, p.y * 3 / length - 1 + open);
    }
}

static void block_draw_sun(ModelDraw* d) {
    block_node_sun(d->voxels, d->depth, d->range);
}
