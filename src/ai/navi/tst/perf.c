// tst: perf_navi_octree, what a chunk's heat costs (navi_build): us to work it out and its bytes, ground flat and hilly,
//   its realm of 5 blocks, 210 (a game's) and 255
//  - bare: a chunk among the 26 round it, navi_octree's blocks
//  - run: bash bsh/tests/perf.sh perf_navi_octree --release
#define zox_tst_navi_times 201

static int zox_tst_navi_faster(const void* a, const void* b) {
    const double x = *(const double*) a, y = *(const double*) b;
    return (x > y) - (x < y);
}

static void zox_tst_navi_hills(ecs* world, entity chunk, byte flat) {
    const int3 p = int3_scale(zox_getv(chunk, ChunkPosition), 16);
    const chunk_voxels voxels = chunk_voxels_of(world, chunk);
    collapse_VoxelNode(voxels.tree);
    *voxels.tree = octree_leaf(0);
    for (int x = 0; x < 16; x++) for (int z = 0; z < 16; z++) {
        const int height = flat ? 8 : (int) (8 + sinf((p.x + x) * 0.3f) * 5 + cosf((p.z + z) * 0.4f) * 3);
        for (int y = 0; y < 16 && p.y + y < height; y++) {
            set_chunk_voxel(voxels, zox_tst_navi_depth, (byte3) { x, y, z }, zox_tst_navi_blocks[(x + z) % 7 ? navi_stone : navi_road], 0);
        }
    }
    reduce_VoxelNode(voxels.tree);
}

static byte zox_tst_perf_navi_ready(ecs* world) {
    if (!zox_tst_navi_terrain) {
        zox_tst_navi_world(world);
        int3 p;
        for (p.x = -1; p.x <= 1; p.x++) for (p.y = -1; p.y <= 1; p.y++) for (p.z = -1; p.z <= 1; p.z++) {
            if (p.y || p.z || p.x < 0) {
                zox_tst_navi_chunk(world, p, navi_stone);
            }
        }
        return 0;
    }
    return 1;
}

// its realm filled up to a length with blocks none of its chunks has: what each costs a chunk that hasn't got it
static void zox_tst_perf_navi_fill(ecs* world, int length) {
    BlockLinks* blocks = zox_getm(zox_tst_navi_realm, BlockLinks);
    while (blocks->length < length) {
        const entity block = zox_new();
        zox_setv(block, BlockCollider, zox_block_solid);
        add_to_BlockLinks(blocks, block);
    }
}

static void zox_tst_perf_navi_check(ecs* world) {
    const char* names[] = { "hills", "flat" };
    const int lengths[] = { 5, 210, 255 };
    byte warm[16];
    memset(warm, navi_mild, sizeof(warm));
    for (byte l = 0; l < 3; l++) for (byte flat = 0; flat < 2; flat++) {
        zox_tst_perf_navi_fill(world, lengths[l]);
        int3 p;
        for (p.x = -1; p.x <= 1; p.x++) for (p.y = -1; p.y <= 1; p.y++) for (p.z = -1; p.z <= 1; p.z++) {
            zox_tst_navi_hills(world, int3_hashmap_get(zox_get(zox_tst_navi_terrain, ChunkLinks)->value, p), flat);
        }
        double times[zox_tst_navi_times];
        uint nodes = 0;
        for (int i = 0; i < zox_tst_navi_times; i++) {
            NaviOctree octree = octree_leaf_init(navi_none);
            const double began = current_time_in_seconds();
            navi_build(world, zox_tst_navi_terrain, int3_zero, zox_tst_navi_depth, warm, &octree);
            times[i] = current_time_in_seconds() - began;
            nodes = count_nodes_NaviOctree(&octree);
            collapse_NaviOctree(&octree);
        }
        qsort(times, zox_tst_navi_times, sizeof(double), zox_tst_navi_faster);
        char what[48], unit[48];
        snprintf(what, sizeof(what), "%s, a chunk, of %i blocks", names[flat], lengths[l]);
        snprintf(unit, sizeof(unit), "us, slowest [%.1f]", times[zox_tst_navi_times - 1] * 1000000);
        zox_tst_perf(what, times[zox_tst_navi_times / 2] * 1000000, unit);
        if (!l) {
            zox_tst_perf(what, nodes * sizeof(NaviOctree), "bytes");
        }
        zox_tst_check(nodes > 1 && nodes < 4681, "[%s] is [%u] nodes", names[flat], nodes);
    }
}
