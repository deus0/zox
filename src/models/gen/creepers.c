// creepers on a wall, a cellular automaton over its face: creeper_cells a side, x across and y up, out from the back (z 0)
//  - where they cross its sides is its edges' seed's, the same on every model of that seed: any two beside or over each other
//    join. What grows between is each model's own
//  - a cell grows where just one of the 4 round it has, sooner up and down than across: thin stems that branch and never
//    close to a mass. Two that meet end to end join
//  - leaves on the stems, a cell further out, and beside them, the shades' lighter half
#define creeper_cells 16
#define creeper_steps 14        // grown on from both ends till they about meet: more fills the wall

static void creepers_grow(byte cells[creeper_cells][creeper_cells], uint edges, uint* random) {
    const int last = creeper_cells - 1;
    uint edge = seed_stream(edges, 0);
    const int across = seed_next_range(&edge, 3, last - 2), up = seed_next_range(&edge, 4, last - 3);
    memset(cells, 0, creeper_cells * creeper_cells);
    cells[0][across] = cells[last][across] = cells[up][0] = cells[up][last] = 1;
    for (byte step = 0; step < creeper_steps; step++) {
        byte grown[creeper_cells][creeper_cells];
        memcpy(grown, cells, sizeof(grown));
        for (int x = 1; x < last; x++) for (int y = 1; y < last; y++) {
            const byte tall = cells[x][y - 1] + cells[x][y + 1], wide = cells[x - 1][y] + cells[x + 1][y];
            const byte grows = tall + wide == 1 ? seed_next_chance(random, tall ? 50 : 6) : (tall == 2) != (wide == 2) && tall + wide == 2;
            grown[x][y] = cells[x][y] || grows;
        }
        memcpy(cells, grown, sizeof(grown));
    }
}

// a cell's voxels, more than one in a finer model
static void creeper_cell(VoxelNode* voxels, byte depth, int x, int y, int z, byte voxel) {
    const int length = octree_size(depth);
    const int3 from = { x * length / creeper_cells, y * length / creeper_cells, z * length / creeper_cells };
    const int size = int_max(1, length / creeper_cells);
    for (int i = 0; i < size; i++) for (int j = 0; j < size; j++) for (int k = 0; k < size; k++) {
        set_voxel_safe(voxels, depth, (byte3) { from.x + i, from.y + j, from.z + k }, voxel);
    }
}

void build_vox_creepers(VoxelNode* voxels, byte depth, byte2 range, uint edges, uint* random) {
    byte cells[creeper_cells][creeper_cells];
    creepers_grow(cells, edges, random);
    const int middle = (range.x + range.y) / 2;
    for (int x = 0; x < creeper_cells; x++) for (int y = 0; y < creeper_cells; y++) {
        if (cells[x][y]) {
            creeper_cell(voxels, depth, x, y, 0, seed_next_range(random, range.x, middle + 1));
        }
        const byte inside = x > 0 && y > 0 && x < creeper_cells - 1 && y < creeper_cells - 1;     // its sides are its edges' alone
        const byte beside = inside && (cells[x - 1][y] || cells[x + 1][y]);
        if (cells[x][y] ? seed_next_chance(random, 40) : beside && seed_next_chance(random, 20)) {
            creeper_cell(voxels, depth, x, y, cells[x][y], seed_next_range(random, middle, range.y + 1));
        }
    }
}
