zox_tag(ModelCellsNode);        // a grid of cells (CellGrid), gaps and chipped edges the dark, rows staggered (bricks)

// a cell's shade (its tone) from its place and the run's salt: one stone or brick lighter or darker than the next
static inline byte block_cell_shade(uint salt, int x, int y, int z, byte2 shades) {
    uint h = salt ^ (uint) x * 73856093u ^ (uint) y * 19349663u ^ (uint) z * 83492791u;
    noise_rand(&h);
    return shades.x + noise_rand(&h) % byte_max(1, shades.y - shades.x + 1);
}

// cells (grid: cells across each axis) a tone each, a voxel's shade near its cell's, a voxel's gap between them the
//  dark, every other row staggered half a cell, a cell's edge voxels chipped to the dark now and then (more on bigger
//  blocks)
static void block_node_cells(VoxelNode* voxels, byte depth, byte3 grid, byte2 shades, byte dark, uint* random) {
    const ushort size = octree_size(depth);
    if (size == 1) {
        set_VoxelNode(voxels, depth, byte3_zero, dark);
        return;
    }
    const byte gap = 1;
    const ushort w = int_max(2, size / byte_max(1, grid.x));
    const ushort h = int_max(2, size / byte_max(1, grid.y));
    const ushort d = int_max(2, size / byte_max(1, grid.z));
    const byte chip_chance = byte_max(1, size / 8);   // percent
    const uint salt = noise_rand(random);
    ushort3 p;
    for (p.y = 0; p.y < size; p.y++) {
        const byte row = p.y / (h + gap);
        const int stagger = row & 1 ? w / 2 + gap : 0;
        for (p.x = 0; p.x < size; p.x++) {
            const int x = (p.x + stagger) % (w + gap);
            const int cell_x = (p.x + stagger) / (w + gap);
            for (p.z = 0; p.z < size; p.z++) {
                const int z = p.z % (d + gap);
                const int cell_z = p.z / (d + gap);
                const byte in_cell = x < w && p.y % (h + gap) < h && z < d;
                byte voxel = dark;
                if (in_cell) {
                    const byte edge = x < 2 || x >= w - 2 || z < 1 || z >= d - 1;
                    const byte chip = noise_rand(random) % 100 < chip_chance && edge;
                    if (chip) {
                        voxel = dark;
                    } else {
                        const int v = block_cell_shade(salt, cell_x, row, cell_z, shades) + (int) (noise_rand(random) % 3) - 1;
                        voxel = v < shades.x ? shades.x : v > shades.y ? shades.y : v;
                    }
                }
                set_VoxelNode(voxels, depth, ushort3_to_byte3(p), voxel);
            }
        }
    }
}

static void block_draw_cells(ModelDraw* d) {
    ecs* world = d->world;
    const entity node = d->s->step->node;
    const byte3 grid = zox_has(node, CellGrid) ? zox_getv(node, CellGrid) : (byte3) { 4, 8, 4 };
    block_node_cells(d->voxels, d->depth, grid, block_vox_shades(world, d->vox), block_vox_dark(world, d->vox), &d->random);
}
