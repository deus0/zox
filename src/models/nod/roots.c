zox_tag(ModelRootsNode);        // Count thin dark roots down from the top (dirt under grass)

// count thin roots from the top down half the cube, wandering a voxel sideways now and then, the dark
static void block_node_roots(VoxelNode* voxels, byte depth, byte dark, byte count, uint* random) {
    const int length = octree_size(depth);
    for (byte i = 0; i < count && dark; i++) {
        int x = noise_rand(random) % length, z = noise_rand(random) % length;
        for (int y = length - 1; y >= length / 2; y--) {
            const byte3 p = { x, y, z };
            if (getv_VoxelNode(voxels, depth, p)) {
                set_VoxelNode(voxels, depth, p, dark);
            }
            const uint turn = noise_rand(random) % 6;
            x = turn == 0 && x > 0 ? x - 1 : turn == 1 && x < length - 1 ? x + 1 : x;
            z = turn == 2 && z > 0 ? z - 1 : turn == 3 && z < length - 1 ? z + 1 : z;
        }
    }
}

static void block_draw_roots(ModelDraw* d) {
    block_node_roots(d->voxels, d->depth, d->dark, model_byte_input(d->s, zox_id(PinA)), &d->random);
}
