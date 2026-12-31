// tst: perf_voxel_nodes, what the least things done to a chunk's voxels cost, nanoseconds each
//  - bare: chunks of its own, hills with 256 plants on them, 32 kinds, no systems
//  - read, coarse_1, coarse_2: a voxel read at full detail, one and two lods coarser, as light and rays do
//  - grid, grid_1, grid_2: the chunk into a mesh's grid (a whole one, not a voxel), at the same three
//  - open: the first edit in an even 4 x 4 x 4. again: one beside it
//  - link, link_of_4: a plant's entity found by its voxel, and a door's in a chunk of four. links: all of them gone over
//  - linked: a plant looked for, then its entity put at its voxel, as they spawn
//  - run: bash bsh/tst.sh perf_voxel_nodes --release
#define zox_tst_pvn_depth 4
#define zox_tst_pvn_side 16
#define zox_tst_pvn_plants (zox_tst_pvn_side * zox_tst_pvn_side)
#define zox_tst_pvn_runs 200
entity zox_tst_pvn_hills = 0, zox_tst_pvn_doors, zox_tst_pvn_even, zox_tst_pvn_planted, zox_tst_pvn_vode;

static entity zox_tst_pvn_chunk(ecs* world) {
    const entity e = zox_new();
    zox_setv(e, VoxelNode, 0);
    zox_setv(e, VoxelNodeLock, 0);
    zox_setv(e, NodeDepth, zox_tst_pvn_depth);
    zox_setv(e, ChunkBlocks, 0);
    zox_setv(e, VoxelLinks, NULL);
    return e;
}

static byte zox_tst_pvn_ready(ecs* world) {
    if (zox_tst_pvn_hills) {
        return 1;
    }
    zox_tst_pvn_hills = zox_tst_pvn_chunk(world);
    zox_tst_pvn_doors = zox_tst_pvn_chunk(world);
    zox_tst_pvn_even = zox_tst_pvn_chunk(world);
    zox_tst_pvn_planted = zox_tst_pvn_chunk(world);
    zox_tst_pvn_vode = zox_new();
    return 0;
}

static byte3 zox_tst_pvn_plant(int i) {
    const byte x = i / zox_tst_pvn_side, z = i % zox_tst_pvn_side;
    return (byte3) { x, 6 + (int) (2 * sinf(x * 0.5f) + 2 * cosf(z * 0.4f)), z };
}

// the chunk begun again, its links gone
static chunk_voxels zox_tst_pvn_again(ecs* world, entity chunk, byte is_hills) {
    const chunk_voxels voxels = chunk_voxels_of(world, chunk);
    collapse_VoxelNode(voxels.tree);
    *voxels.tree = octree_leaf(0);
    dispose_VoxelLinks(zox_getm(chunk, VoxelLinks));
    for (int i = 0; is_hills && i < zox_tst_pvn_plants; i++) {
        const byte3 plant = zox_tst_pvn_plant(i);
        for (byte y = 0; y <= plant.y; y++) {
            set_chunk_voxel(voxels, zox_tst_pvn_depth, (byte3) { plant.x, y, plant.z },
                y == plant.y ? 40 : y + 1 == plant.y ? 1 + (plant.x / 3 + plant.z / 5) % 30 : 300, 0);
        }
    }
    optimize_reduce_VoxelNode(voxels.tree);
    return voxels;
}

// a plant looked for, then linked
static void zox_tst_pvn_link(ecs* world, entity chunk, byte3 position) {
    if (chunk_voxel_link(world, chunk, position)) {
        return;
    }
    chunk_voxel_set_link(world, chunk, position, zox_tst_pvn_vode);
}

static uint zox_tst_pvn_reads(chunk_voxels voxels, byte coarser) {
    const byte depth = zox_tst_pvn_depth - coarser, side = zox_tst_pvn_side >> coarser;
    uint sum = 0;
    for (int i = 0; i < 4096; i++) {
        const int at = i * 1237 & 4095;     // not one after another
        sum += chunk_voxel(voxels, depth, (byte3) { (at >> 8) % side, (at >> 4 & 15) % side, (at & 15) % side });
    }
    return sum;
}

static uint zox_tst_pvn_finds(ecs* world, entity chunk, int of) {
    uint found = 0;
    for (int i = 0; i < zox_tst_pvn_plants; i++) {
        found += chunk_voxel_link(world, chunk, zox_tst_pvn_plant(i % of * (zox_tst_pvn_plants / of))) == zox_tst_pvn_vode;
    }
    return found;
}

static void zox_tst_pvn_check(ecs* world) {
    enum { read, coarse_1, coarse_2, grid, grid_1, grid_2, open, again, linked, link, link_of_4, links, whats };
    const char* names[] = { "read", "coarse_1", "coarse_2", "grid", "grid_1", "grid_2", "open", "again", "linked", "link", "link_of_4", "links" };
    zox_tst_bench benches[whats] = { 0 };
    ushort cells[4096];
    uint sums[3] = { 0 }, filled = 0, found = 0, valid = 0, kept = 0;
    const chunk_voxels hills = zox_tst_pvn_again(world, zox_tst_pvn_hills, 1);
    zox_tst_pvn_again(world, zox_tst_pvn_doors, 1);
    for (int i = 0; i < 4; i++) {
        zox_tst_pvn_link(world, zox_tst_pvn_doors, zox_tst_pvn_plant(i * zox_tst_pvn_plants / 4));
    }
    for (int run = 0; run < zox_tst_pvn_runs; run++) {
        for (byte coarser = 0; coarser < 3; coarser++) {
            const byte depth = zox_tst_pvn_depth - coarser;
            double began = get_time_ms();
            sums[coarser] += zox_tst_pvn_reads(hills, coarser);
            zox_tst_bench_add(&benches[read + coarser], get_time_ms() - began, 4096);
            began = get_time_ms();
            ChunkBlocks kinds = { 0 };
            chunk_voxels_fill(hills, depth, depth, int3_zero, cells, zox_tst_pvn_side >> coarser, &kinds);
            zox_tst_bench_add(&benches[grid + coarser], get_time_ms() - began, 1);
            filled += kinds.value[cells[0]] == 300;
            dispose_ChunkBlocks(&kinds);
        }
        const chunk_voxels even = zox_tst_pvn_again(world, zox_tst_pvn_even, 0);
        for (byte beside = 0; beside < 2; beside++) {
            const double began = get_time_ms();
            for (int i = 0; i < 64; i++) {
                kept += set_chunk_voxel(even, zox_tst_pvn_depth, (byte3) { (i & 3) * 4 + beside, (i >> 2 & 3) * 4, (i >> 4) * 4 }, 7, 0);
            }
            zox_tst_bench_add(&benches[open + beside], get_time_ms() - began, 64);
        }
        zox_tst_pvn_again(world, zox_tst_pvn_planted, 1);
        double began = get_time_ms();
        for (int i = 0; i < zox_tst_pvn_plants; i++) {
            zox_tst_pvn_link(world, zox_tst_pvn_planted, zox_tst_pvn_plant(i));
        }
        zox_tst_bench_add(&benches[linked], get_time_ms() - began, zox_tst_pvn_plants);
        began = get_time_ms();
        found += zox_tst_pvn_finds(world, zox_tst_pvn_planted, zox_tst_pvn_plants);
        zox_tst_bench_add(&benches[link], get_time_ms() - began, zox_tst_pvn_plants);
        began = get_time_ms();
        found += zox_tst_pvn_finds(world, zox_tst_pvn_doors, 4);
        zox_tst_bench_add(&benches[link_of_4], get_time_ms() - began, zox_tst_pvn_plants);
        began = get_time_ms();
        found += zox_tst_voxel_links_count(world, zox_tst_pvn_planted, &valid);
        zox_tst_bench_add(&benches[links], get_time_ms() - began, 1);
    }
    zox_tst_check(sums[0] && sums[1] && sums[2] && filled == 3 * zox_tst_pvn_runs, "a read gave only air, or [%u] grids began with stone", filled);
    zox_tst_check(kept == 128 * zox_tst_pvn_runs && found == 3 * zox_tst_pvn_plants * zox_tst_pvn_runs, "[%u] edits, [%u] links found", kept, found);
    for (byte i = 0; i < whats; i++) {
        char unit[64];
        snprintf(unit, sizeof(unit), "ns, slowest [%.1f]", benches[i].slowest);
        zox_tst_perf(names[i], zox_tst_bench_average(&benches[i]), unit);
    }
}

void zox_tsts_perf_nodes() {
    zox_tst_add("perf_voxel_nodes", zox_tst_pvn_ready, zox_tst_pvn_check, 60);
    zox_tst_set_setup("perf_voxel_nodes", NULL, 1);
    zox_tst_set_perf("perf_voxel_nodes");
}
