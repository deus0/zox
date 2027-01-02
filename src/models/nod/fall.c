zox_tag(ModelFallNode);         // its voxels fall: dropped, then slid off heaps' edges till they settle (debris)
zox_tag(ModelTossNode);         // what's made dropped on the floor its PinA "count" times, each turned its own way (gen/toss.c)

// a step of gravity on a flat copy of the voxels (x, y, z: y up): each voxel, lowest first, falls if air's under it,
//  else slides down a diagonal (a random way first) if beside it and under that are air; 1 if any moved
static byte block_fall_step(byte* grid, int length, uint* random) {
    const int3 ways[4] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
    byte moved = 0;
    for (int y = 1; y < length; y++) for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        const int at = (x * length + y) * length + z;
        if (!grid[at]) {
            continue;
        }
        int to = at - length;   // under it
        if (grid[to]) {
            to = -1;
            const byte first = noise_rand(random) % 4;
            for (byte k = 0; k < 4 && to < 0; k++) {
                const int3 w = ways[(first + k) % 4];
                const int nx = x + w.x, nz = z + w.z;
                const int side = (nx * length + y) * length + nz;
                if (nx >= 0 && nz >= 0 && nx < length && nz < length && !grid[side] && !grid[side - length]) {
                    to = side - length;
                }
            }
        }
        if (to >= 0) {
            grid[to] = grid[at];
            grid[at] = 0;
            moved = 1;
        }
    }
    return moved;
}

// the voxels fall and settle into heaps (a slope of 45 at most), as loose rubble would
static void block_node_fall(VoxelNode* voxels, byte depth, uint* random) {
    const int length = octree_size(depth);
    byte* grid = malloc(length * length * length);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
        grid[(p.x * length + p.y) * length + p.z] = getv_VoxelNode(voxels, depth, ushort3_to_byte3(p));
    }
    for (int i = 0; i < length * 2 && block_fall_step(grid, length, random); i++) { }
    for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
        set_VoxelNode(voxels, depth, ushort3_to_byte3(p), grid[(p.x * length + p.y) * length + p.z]);
    }
    free(grid);
}

static void block_draw_toss(ModelDraw* d) {
    build_vox_toss(d->voxels, d->depth, model_byte_input(d->s, zox_id(PinA)), &d->random);
}

static void block_draw_fall(ModelDraw* d) {
    block_node_fall(d->voxels, d->depth, &d->random);
}

// the graph editor's create menu
entity spawn_node_model_toss_default(ecs* world) {
    return spawn_node_model_byte(world, zox_id(ModelTossNode), "count", 1);
}
