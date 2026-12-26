// tst: creepers, vines over what a block holds join block to block and leave most of it bare (build_vox_creepers,
//  models/gen/creepers.c)
//  - 16 shared models of one edges' seed: each one's stems cross its sides at the same cells, its left as its right, its
//    top as its bottom; no two the same between; on the back, no more than a cell out, most of a wall bare
//  - another edges' seed crosses elsewhere
//  - ones of their own for their place, turned any of 6 ways: along a wall, into an inside corner and round an outside
//    one, a side's crossings are its neighbour's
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

// one at a place, holding a side and joining over its edge to another; the cells it has along that edge, a bit each
static uint zox_tst_creepers_edge(int3 place, byte side, byte other) {
    const ModelJoins joins = { place, 1u << side | 1u << block_edge(side, other), side };
    VoxelNode voxels;
    create_VoxelNode(&voxels);
    uint random = seed_stream(position_seed(5, place), side), cells = 0;
    build_vox_creepers(&voxels, 4, (byte2) { 1, 6 }, 7, &joins, &random);
    const float4 rotation = block_side_rotation(side);
    const byte along = 3 - side / 2 - other / 2;
    for (int i = 0; i < 16; i++) {
        int3 cell = int3_scale(int3_add(block_side_way(side), block_side_way(other)), 15);     // from its middle, in half cells
        *int3_axis(&cell, along) = 2 * i - 15;
        byte3 at;
        for (byte axis = 0; axis < 3; axis++) {
            int3 way = int3_zero;
            *int3_axis(&way, axis) = 1;
            const float3 turned = float4_rotate_float3(rotation, int3_to_float3(way));
            const int place_on = (int) roundf(turned.x * cell.x + turned.y * cell.y + turned.z * cell.z);
            *(axis == 0 ? &at.x : axis == 1 ? &at.y : &at.z) = (place_on + 15) / 2;
        }
        cells |= (uint) (getv_VoxelNode(&voxels, 4, at) != 0) << i;
    }
    collapse_VoxelNode(&voxels);
    return cells;
}

static void zox_tst_creepers_joins(void) {
    int crossed = 0, beside = 0, inside = 0, outside = 0, unturned = 0;
    for (byte side = 0; side < block_sides_count; side++) {
        const float3 back = float4_rotate_float3(block_side_rotation(side), (float3) { 0, 0, -1 });
        const int3 way = block_side_way(side);
        unturned += float3_distance(back, int3_to_float3(way)) > 0.01f;
        for (byte other = 0; other < block_sides_count; other++) {
            if (other / 2 == side / 2) {
                continue;
            }
            for (int i = 0; i < 8; i++) {
                const int3 place = { i * 3 - 9, i * 5 - 20, 7 - i }, to = block_side_way(other);
                const uint cells = zox_tst_creepers_edge(place, side, other);
                crossed += cells != 0;
                beside += cells != zox_tst_creepers_edge(int3_add(place, to), side, other ^ 1);
                inside += cells != zox_tst_creepers_edge(place, other, side);
                outside += cells != zox_tst_creepers_edge(int3_add(place, int3_add(way, to)), other ^ 1, side ^ 1);
            }
        }
    }
    zox_tst_check(!unturned, "[%i] sides' models aren't turned to them", unturned);
    zox_tst_check(crossed > 96 && crossed < 192, "[%i] of 192 edges are crossed", crossed);
    zox_tst_check(!beside && !inside && !outside, "of 192 edges [%i] don't join the block beside, [%i] an inside corner, [%i] an outside one",
        beside, inside, outside);
}

void zox_tst_creepers_check(ecs* world) {
    (void) world;
    const ModelJoins shared = { .side = 4 };
    uint sides[4] = { 0 }, hashes[zox_tst_creepers_count];
    int apart = 0, alike = 0, most = 0, out = 0;
    for (byte i = 0; i <= zox_tst_creepers_count; i++) {
        const byte is_other = i == zox_tst_creepers_count;      // the last: another edges' seed
        VoxelNode voxels;
        create_VoxelNode(&voxels);
        uint random = seed_stream(100 + i, 0), hash = 0;
        build_vox_creepers(&voxels, 4, (byte2) { 1, 6 }, is_other ? 8 : 7, &shared, &random);
        int covered = 0;
        for (byte x = 0; x < 16; x++) for (byte y = 0; y < 16; y++) {
            covered += getv_VoxelNode(&voxels, 4, (byte3) { x, y, 0 }) || getv_VoxelNode(&voxels, 4, (byte3) { x, y, 1 });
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
    zox_tst_check(most < 160, "one covers [%i] of 256 cells", most);
    zox_tst_check(!out, "[%i] voxels stand off the wall", out);
    zox_tst_creepers_joins();
}
