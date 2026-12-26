// tst: creepers, vines on a wall join block to block and leave most of it bare (build_vox_creepers, models/gen/creepers.c)
//  - 16 models of one edges' seed: each one's stems cross its sides at the same cells, its left as its right, its top as
//    its bottom; no two the same between
//  - they're on the back, stems and leaves on under half of its cells
//  - another edges' seed crosses elsewhere
//  - run: bash bsh/tst.sh creepers
#define zox_tst_creepers_count 16

// a side's crossings, a bit a cell, from a model's back
static uint zox_tst_creepers_side(const VoxelNode* voxels, byte side) {
    uint cells = 0;
    for (byte i = 0; i < 16; i++) {
        const byte3 p = side < 2 ? (byte3) { side * 15, i, 0 } : (byte3) { i, (side - 2) * 15, 0 };
        cells |= (uint) (getv_VoxelNode(voxels, 4, p) != 0) << i;
    }
    return cells;
}

void zox_tst_creepers_check(ecs* world) {
    (void) world;
    uint sides[4] = { 0 }, hashes[zox_tst_creepers_count];
    int apart = 0, alike = 0, most = 0, out = 0;
    for (byte i = 0; i <= zox_tst_creepers_count; i++) {
        const byte is_other = i == zox_tst_creepers_count;      // the last: another edges' seed
        VoxelNode voxels;
        create_VoxelNode(&voxels);
        uint random = seed_stream(100 + i, 0), hash = 0;
        build_vox_creepers(&voxels, 4, (byte2) { 1, 6 }, is_other ? 8 : 7, &random);
        int covered = 0;
        for (byte x = 0; x < 16; x++) for (byte y = 0; y < 16; y++) {
            covered += getv_VoxelNode(&voxels, 4, (byte3) { x, y, 0 }) != 0;
            hash = hash * 31 + getv_VoxelNode(&voxels, 4, (byte3) { x, y, 0 });
            for (byte z = 2; z < 16; z++) {
                out += getv_VoxelNode(&voxels, 4, (byte3) { x, y, z }) != 0;
            }
        }
        most = int_max(most, covered);
        uint now[4];
        for (byte side = 0; side < 4; side++) {
            now[side] = zox_tst_creepers_side(&voxels, side);
        }
        collapse_VoxelNode(&voxels);
        if (is_other) {
            zox_tst_check(now[0] != sides[0] || now[2] != sides[2], "another edges' seed crosses at the same cells");
            break;
        }
        for (byte side = 0; side < 4; side++) {
            sides[side] = i ? sides[side] : now[side];
            apart += !now[side] || now[side] != sides[side & 2];
        }
        for (byte j = 0; j < i; j++) {
            alike += hashes[j] == hash;
        }
        hashes[i] = hash;
    }
    zox_tst_check(!apart, "[%i] sides don't join another's", apart);
    zox_tst_check(!alike, "[%i] models are the same as another", alike);
    zox_tst_check(most < 128, "one covers [%i] of 256 cells", most);
    zox_tst_check(!out, "[%i] voxels stand off the wall", out);
}
